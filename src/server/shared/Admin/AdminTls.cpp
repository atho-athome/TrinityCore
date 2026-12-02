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


#include "AdminTls.h"
#include "Config.h"
#include "StringFormat.h"
#include <openssl/ssl.h>
#include <openssl/x509_vfy.h>

namespace Trinity::Admin
{
MutualTlsConfig ReadMutualTlsConfig()
{
    return
    {
        .CertFile = sConfigMgr->GetStringDefault("Admin.CertFile", ""),
        .KeyFile = sConfigMgr->GetStringDefault("Admin.KeyFile", ""),
        .ClientCAFile = sConfigMgr->GetStringDefault("Admin.ClientCAFile", ""),
        .AllowedClientCN = sConfigMgr->GetStringDefault("Admin.AllowedClientCN", "")
    };
}

Optional<std::string> ConfigureMutualTls(boost::asio::ssl::context& context, MutualTlsConfig const& config)
{
    if (config.CertFile.empty() || config.KeyFile.empty() || config.ClientCAFile.empty() || config.AllowedClientCN.empty())
        return "Admin.CertFile, Admin.KeyFile, Admin.ClientCAFile and Admin.AllowedClientCN must all be set";

    SSL_CTX* native = context.native_handle();
    if (!SSL_CTX_set_min_proto_version(native, TLS1_3_VERSION))
        return "OpenSSL refuses TLS 1.3 only";

    boost::system::error_code error;
    auto failed = [&](std::string_view what, std::string const& file) -> Optional<std::string>
    {
        if (!error)
            return {};
        return Trinity::StringFormat("{} {}: {}", what, file, error.message());
    };

    context.use_certificate_chain_file(config.CertFile, error);
    if (Optional<std::string> message = failed("Cannot load Admin.CertFile", config.CertFile))
        return message;

    context.use_private_key_file(config.KeyFile, boost::asio::ssl::context::pem, error);
    if (Optional<std::string> message = failed("Cannot load Admin.KeyFile", config.KeyFile))
        return message;

    context.load_verify_file(config.ClientCAFile, error);
    if (Optional<std::string> message = failed("Cannot load Admin.ClientCAFile", config.ClientCAFile))
        return message;

    if (STACK_OF(X509_NAME)* clientCas = SSL_load_client_CA_file(config.ClientCAFile.c_str()))
        SSL_CTX_set_client_CA_list(native, clientCas);

    X509_VERIFY_PARAM* verifyParam = SSL_CTX_get0_param(native);
    if (!X509_VERIFY_PARAM_set_purpose(verifyParam, X509_PURPOSE_SSL_CLIENT)
        || !X509_VERIFY_PARAM_set1_host(verifyParam, config.AllowedClientCN.c_str(), config.AllowedClientCN.size()))
        return Trinity::StringFormat("Cannot pin the client certificate to Admin.AllowedClientCN {}", config.AllowedClientCN);
    X509_VERIFY_PARAM_set_hostflags(verifyParam, X509_CHECK_FLAG_NO_WILDCARDS);

    context.set_verify_mode(boost::asio::ssl::verify_peer | boost::asio::ssl::verify_fail_if_no_peer_cert);
    SSL_CTX_set_session_cache_mode(native, SSL_SESS_CACHE_OFF);
    if (!SSL_CTX_set_num_tickets(native, 0))
        return "OpenSSL refuses to turn off TLS session tickets";
    return {};
}
}
