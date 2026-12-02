/*
 * This file is part of the TrinityCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the
 * Free Software Foundation; either version 2 of the License, or (at your
 * option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program. If not, see <http://www.gnu.org/licenses/>.
 */


#include "tc_catch2.h"

#include "AdminTls.h"
#include <boost/asio/io_context.hpp>
#include <boost/asio/ip/tcp.hpp>
#include <boost/asio/ssl/context.hpp>
#include <boost/asio/read.hpp>
#include <boost/asio/ssl/stream.hpp>
#include <boost/asio/write.hpp>
#include <openssl/evp.h>
#include <openssl/pem.h>
#include <openssl/x509.h>
#include <openssl/x509v3.h>
#include <array>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <memory>
#include <random>

using namespace Trinity::Admin;

namespace
{
constexpr char const* PanelName = "panel-client.admin.forever.local";

using KeyPtr = std::unique_ptr<EVP_PKEY, decltype(&EVP_PKEY_free)>;
using CertPtr = std::unique_ptr<X509, decltype(&X509_free)>;

struct Identity
{
    KeyPtr Key{ nullptr, &EVP_PKEY_free };
    CertPtr Cert{ nullptr, &X509_free };
};

enum class Usage
{
    Ca,
    ClientAuth,
    ServerAuth
};

void AddExtension(X509* cert, X509* issuer, int nid, char const* value)
{
    X509V3_CTX context;
    X509V3_set_ctx_nodb(&context);
    X509V3_set_ctx(&context, issuer, cert, nullptr, nullptr, 0);
    X509_EXTENSION* extension = X509V3_EXT_conf_nid(nullptr, &context, nid, value);
    REQUIRE(extension);
    REQUIRE(X509_add_ext(cert, extension, -1));
    X509_EXTENSION_free(extension);
}

Identity MakeIdentity(std::string const& name, Usage usage, Identity const* issuer)
{
    static long serial = 1;

    Identity identity;
    identity.Key.reset(EVP_EC_gen("P-256"));
    REQUIRE(identity.Key);
    identity.Cert.reset(X509_new());
    X509* cert = identity.Cert.get();
    X509_set_version(cert, 2);
    ASN1_INTEGER_set(X509_get_serialNumber(cert), serial++);
    X509_gmtime_adj(X509_getm_notBefore(cert), -60);
    X509_gmtime_adj(X509_getm_notAfter(cert), 3600);
    X509_set_pubkey(cert, identity.Key.get());
    X509_NAME_add_entry_by_txt(X509_get_subject_name(cert), "CN", MBSTRING_ASC, reinterpret_cast<unsigned char const*>(name.c_str()), -1, -1, 0);

    X509* issuerCert = issuer ? issuer->Cert.get() : cert;
    X509_set_issuer_name(cert, X509_get_subject_name(issuerCert));

    if (usage == Usage::Ca)
    {
        AddExtension(cert, issuerCert, NID_basic_constraints, "critical,CA:TRUE");
        AddExtension(cert, issuerCert, NID_key_usage, "critical,keyCertSign,cRLSign");
    }
    else
    {
        AddExtension(cert, issuerCert, NID_basic_constraints, "critical,CA:FALSE");
        AddExtension(cert, issuerCert, NID_key_usage, "critical,digitalSignature");
        AddExtension(cert, issuerCert, NID_ext_key_usage, usage == Usage::ClientAuth ? "clientAuth" : "serverAuth");
        AddExtension(cert, issuerCert, NID_subject_alt_name, ("DNS:" + name).c_str());
    }
    AddExtension(cert, issuerCert, NID_subject_key_identifier, "hash");

    REQUIRE(X509_sign(cert, issuer ? issuer->Key.get() : identity.Key.get(), EVP_sha256()));
    return identity;
}

class TempDir
{
public:
    TempDir()
    {
        std::random_device random;
        _path = std::filesystem::temp_directory_path() / ("tc-admin-tls-" + std::to_string(random()) + std::to_string(random()));
        std::filesystem::create_directories(_path);
    }

    ~TempDir()
    {
        std::error_code error;
        std::filesystem::remove_all(_path, error);
    }

    std::string Write(std::string const& name, Identity const& identity, bool withKey) const
    {
        std::filesystem::path certPath = _path / (name + ".crt");
        std::unique_ptr<FILE, decltype(&fclose)> certFile(fopen(certPath.string().c_str(), "w"), &fclose);
        REQUIRE(certFile);
        REQUIRE(PEM_write_X509(certFile.get(), identity.Cert.get()));

        if (withKey)
        {
            std::unique_ptr<FILE, decltype(&fclose)> keyFile(fopen((_path / (name + ".key")).string().c_str(), "w"), &fclose);
            REQUIRE(keyFile);
            REQUIRE(PEM_write_PrivateKey(keyFile.get(), identity.Key.get(), nullptr, nullptr, 0, nullptr, nullptr));
        }

        return certPath.string();
    }

    std::string KeyOf(std::string const& name) const { return (_path / (name + ".key")).string(); }
    std::string PathOf(std::string const& name) const { return (_path / name).string(); }

private:
    std::filesystem::path _path;
};

struct Pki
{
    Pki() : Ca(MakeIdentity("Forever Admin CA", Usage::Ca, nullptr)),
        ForeignCa(MakeIdentity("Somebody Else CA", Usage::Ca, nullptr)),
        Server(MakeIdentity("bnetserver.admin.forever.local", Usage::ServerAuth, &Ca)),
        Panel(MakeIdentity(PanelName, Usage::ClientAuth, &Ca)),
        ForeignPanel(MakeIdentity(PanelName, Usage::ClientAuth, &ForeignCa)),
        OtherClient(MakeIdentity("someone-else.admin.forever.local", Usage::ClientAuth, &Ca)),
        ServerOnly(MakeIdentity(PanelName, Usage::ServerAuth, &Ca))
    {
        Files.CertFile = Dir.Write("server", Server, true);
        Files.KeyFile = Dir.KeyOf("server");
        Files.ClientCAFile = Dir.Write("ca", Ca, false);
        Files.AllowedClientCN = PanelName;
    }

    TempDir Dir;
    Identity Ca;
    Identity ForeignCa;
    Identity Server;
    Identity Panel;
    Identity ForeignPanel;
    Identity OtherClient;
    Identity ServerOnly;
    MutualTlsConfig Files;
};

struct HandshakeOutcome
{
    bool ServerAccepted = false;
    bool Finished = false;
};

void ConfigureServer(boost::asio::ssl::context& serverContext, Pki const& pki)
{
    Optional<std::string> error = ConfigureMutualTls(serverContext, pki.Files);
    REQUIRE(!error);
}

void ConfigureClient(boost::asio::ssl::context& clientContext, Identity const* clientIdentity)
{
    clientContext.set_verify_mode(boost::asio::ssl::verify_none);
    if (clientIdentity)
    {
        REQUIRE(SSL_CTX_use_certificate(clientContext.native_handle(), clientIdentity->Cert.get()) == 1);
        REQUIRE(SSL_CTX_use_PrivateKey(clientContext.native_handle(), clientIdentity->Key.get()) == 1);
    }
}

SSL_SESSION** KeptSession = nullptr;

HandshakeOutcome Handshake(boost::asio::ssl::context& serverContext, boost::asio::ssl::context& clientContext,
    SSL_SESSION* offeredSession = nullptr, SSL_SESSION** keptSession = nullptr)
{
    namespace asio = boost::asio;
    using tcp = asio::ip::tcp;

    asio::io_context io;
    tcp::acceptor acceptor(io, tcp::endpoint(asio::ip::make_address("127.0.0.1"), 0));
    asio::ssl::stream<tcp::socket> server(io, serverContext);
    asio::ssl::stream<tcp::socket> client(io, clientContext);
    if (offeredSession)
        REQUIRE(SSL_set_session(client.native_handle(), offeredSession) == 1);
    if (keptSession)
    {
        SSL_CTX_set_session_cache_mode(clientContext.native_handle(), SSL_SESS_CACHE_CLIENT | SSL_SESS_CACHE_NO_INTERNAL_STORE);
        KeptSession = keptSession;
        SSL_CTX_sess_set_new_cb(clientContext.native_handle(), [](SSL*, SSL_SESSION* session)
        {
            if (!KeptSession)
                return 0;
            if (*KeptSession)
                SSL_SESSION_free(*KeptSession);
            *KeptSession = SSL_SESSION_dup(session);
            return 0;
        });
    }

    HandshakeOutcome outcome;
    std::array<char, 1> received{};
    acceptor.async_accept(server.lowest_layer(), [&](boost::system::error_code const& acceptError)
    {
        REQUIRE(!acceptError);
        server.async_handshake(asio::ssl::stream_base::server, [&](boost::system::error_code const& handshakeError)
        {
            outcome.Finished = true;
            outcome.ServerAccepted = !handshakeError;
            boost::system::error_code ignored;
            if (outcome.ServerAccepted)
                asio::write(server, asio::buffer("!", 1), ignored);
            server.lowest_layer().close(ignored);
        });
    });

    client.lowest_layer().async_connect(acceptor.local_endpoint(), [&](boost::system::error_code const& connectError)
    {
        REQUIRE(!connectError);
        client.async_handshake(asio::ssl::stream_base::client, [&](boost::system::error_code const& handshakeError)
        {
            if (handshakeError)
                return;
            asio::async_read(client, asio::buffer(received), [](boost::system::error_code const&, std::size_t) { });
        });
    });

    io.run_for(std::chrono::seconds(10));
    REQUIRE(outcome.Finished);
    if (outcome.ServerAccepted)
        CHECK(received[0] == '!');
    KeptSession = nullptr;
    return outcome;
}

HandshakeOutcome Connect(Pki const& pki, Identity const* clientIdentity)
{
    boost::asio::ssl::context serverContext(boost::asio::ssl::context::tls_server);
    ConfigureServer(serverContext, pki);
    boost::asio::ssl::context clientContext(boost::asio::ssl::context::tls_client);
    ConfigureClient(clientContext, clientIdentity);
    return Handshake(serverContext, clientContext);
}
}

TEST_CASE("The admin TLS endpoint accepts the panel's client certificate", "[admin][bnet]")
{
    Pki pki;
    CHECK(Connect(pki, &pki.Panel).ServerAccepted);
}

TEST_CASE("The admin TLS endpoint accepts the next connection of a panel that offers the session of its first one", "[admin][bnet]")
{
    Pki pki;
    boost::asio::ssl::context serverContext(boost::asio::ssl::context::tls_server);
    ConfigureServer(serverContext, pki);
    boost::asio::ssl::context clientContext(boost::asio::ssl::context::tls_client);
    ConfigureClient(clientContext, &pki.Panel);

    SSL_SESSION* firstSession = nullptr;
    REQUIRE(Handshake(serverContext, clientContext, nullptr, &firstSession).ServerAccepted);
    HandshakeOutcome second = Handshake(serverContext, clientContext, firstSession);
    SSL_SESSION_free(firstSession);
    CHECK(second.ServerAccepted);
}

TEST_CASE("The admin TLS endpoint rejects a connection without a client certificate", "[admin][bnet]")
{
    Pki pki;
    CHECK_FALSE(Connect(pki, nullptr).ServerAccepted);
}

TEST_CASE("The admin TLS endpoint rejects a client certificate from a foreign CA", "[admin][bnet]")
{
    Pki pki;
    CHECK_FALSE(Connect(pki, &pki.ForeignPanel).ServerAccepted);
}

TEST_CASE("The admin TLS endpoint rejects a client certificate with another name", "[admin][bnet]")
{
    Pki pki;
    CHECK_FALSE(Connect(pki, &pki.OtherClient).ServerAccepted);
}

TEST_CASE("The admin TLS endpoint rejects a certificate that only allows server authentication", "[admin][bnet]")
{
    Pki pki;
    CHECK_FALSE(Connect(pki, &pki.ServerOnly).ServerAccepted);
}

TEST_CASE("The admin TLS setup needs the certificate, key, client CA and allowed client name", "[admin][bnet]")
{
    Pki pki;
    auto failsWith = [](MutualTlsConfig const& config)
    {
        boost::asio::ssl::context context(boost::asio::ssl::context::tls_server);
        return ConfigureMutualTls(context, config);
    };

    CHECK(!failsWith(pki.Files));

    MutualTlsConfig missingName = pki.Files;
    missingName.AllowedClientCN.clear();
    CHECK(failsWith(missingName));

    MutualTlsConfig missingCa = pki.Files;
    missingCa.ClientCAFile.clear();
    CHECK(failsWith(missingCa));

    MutualTlsConfig absentKey = pki.Files;
    absentKey.KeyFile = pki.Dir.PathOf("absent.key");
    Optional<std::string> error = failsWith(absentKey);
    REQUIRE(error);
    CHECK_THAT(*error, Catch::Matchers::ContainsSubstring("Admin.KeyFile"));
}
