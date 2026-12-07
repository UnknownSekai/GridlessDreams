#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <thread>
#include <unordered_map>

#include <nghttp2/nghttp2.h>

#include <mbedtls/ctr_drbg.h>
#include <mbedtls/entropy.h>
#include <mbedtls/error.h>
#include <mbedtls/net_sockets.h>
#include <mbedtls/pk.h>
#include <mbedtls/ssl.h>
#include <mbedtls/x509_crt.h>

#include "config.h"
#include "platform.h"
#include "auth.h"
#include "framing.h"
#include "hub.h"
#include "methods.h"

#include "log.h"

namespace {

using realtime::HubSession;

std::string g_cert_pem;
std::string g_key_pem;

struct ConnCtx;

struct StreamCtx {
    ConnCtx* conn = nullptr;
    int32_t stream_id = 0;
    std::string path;
    std::string authorization;
    bool hub_known = false;
    bool registered = false;
    HubSession session;
    std::string inbuf;
    std::string outbuf;
    bool deferred = false;
};

struct ConnCtx {
    mbedtls_ssl_context* ssl = nullptr;
    nghttp2_session* session = nullptr;
    std::unordered_map<int32_t, StreamCtx*> streams;
};

ssize_t send_cb(nghttp2_session*, const uint8_t* data, size_t length, int, void* user) {
    ConnCtx* c = (ConnCtx*)user;
    int r = mbedtls_ssl_write(c->ssl, data, length);
    if (r == MBEDTLS_ERR_SSL_WANT_READ || r == MBEDTLS_ERR_SSL_WANT_WRITE)
        return NGHTTP2_ERR_WOULDBLOCK;
    if (r < 0) return NGHTTP2_ERR_CALLBACK_FAILURE;
    return r;
}

ssize_t stream_data_read(nghttp2_session*, int32_t, uint8_t* buf, size_t length,
                         uint32_t* data_flags, nghttp2_data_source* source, void*) {
    StreamCtx* s = (StreamCtx*)source->ptr;
    *data_flags |= NGHTTP2_DATA_FLAG_NO_END_STREAM;
    if (s->outbuf.empty()) {
        s->deferred = true;
        return NGHTTP2_ERR_DEFERRED;
    }
    size_t n = length < s->outbuf.size() ? length : s->outbuf.size();
    memcpy(buf, s->outbuf.data(), n);
    s->outbuf.erase(0, n);
    return (ssize_t)n;
}

int on_begin_headers(nghttp2_session* session, const nghttp2_frame* frame, void* user) {
    if (frame->hd.type != NGHTTP2_HEADERS || frame->headers.cat != NGHTTP2_HCAT_REQUEST)
        return 0;
    ConnCtx* c = (ConnCtx*)user;
    StreamCtx* s = new StreamCtx();
    s->conn = c;
    s->stream_id = frame->hd.stream_id;
    c->streams[s->stream_id] = s;
    nghttp2_session_set_stream_user_data(session, s->stream_id, s);
    return 0;
}

int on_header(nghttp2_session* session, const nghttp2_frame* frame, const uint8_t* name,
              size_t namelen, const uint8_t* value, size_t valuelen, uint8_t, void*) {
    if (frame->hd.type != NGHTTP2_HEADERS) return 0;
    StreamCtx* s = (StreamCtx*)nghttp2_session_get_stream_user_data(session, frame->hd.stream_id);
    if (!s) return 0;
    std::string n((const char*)name, namelen);
    if (n == ":path")
        s->path.assign((const char*)value, valuelen);
    else if (n == "authorization")
        s->authorization.assign((const char*)value, valuelen);
    return 0;
}

void begin_hub_stream(StreamCtx* s) {
    const char* hub = realtime::methods::hub_for_path(s->path);
    if (!hub) {
        const nghttp2_nv h404[] = {
            {(uint8_t*)":status", (uint8_t*)"404", 7, 3, NGHTTP2_NV_FLAG_NONE},
            {(uint8_t*)"content-type", (uint8_t*)"application/grpc", 12, 16, NGHTTP2_NV_FLAG_NONE},
            {(uint8_t*)"grpc-status", (uint8_t*)"12", 11, 2, NGHTTP2_NV_FLAG_NONE},
            {(uint8_t*)"grpc-message", (uint8_t*)"unknown hub", 12, 11, NGHTTP2_NV_FLAG_NONE},
        };
        nghttp2_submit_response(s->conn->session, s->stream_id, h404, 4, nullptr);
        return;
    }

    s->hub_known = true;
    s->session.hub = hub;
    StreamCtx* sp = s;
    s->session.send = [sp](const std::string& payload) {
        sp->outbuf += realtime::framing::wrap_grpc_frame(payload);
        if (sp->deferred) {
            sp->deferred = false;
            nghttp2_session_resume_data(sp->conn->session, sp->stream_id);
        }
    };

    std::string tok = s->authorization;
    if (tok.size() >= 7) {
        std::string pfx = tok.substr(0, 7);
        for (auto& ch : pfx) ch = (char)tolower((unsigned char)ch);
        if (pfx == "bearer ") tok = tok.substr(7);
    }
    while (!tok.empty() && (tok.front() == ' ' || tok.front() == '\t')) tok.erase(0, 1);
    while (!tok.empty() && (tok.back() == ' ' || tok.back() == '\t')) tok.pop_back();

    auto uid = auth::decode_jwt(tok, true);
    if (uid.has_value()) {
        s->session.user_id = *uid;
    } else {
        s->session.user_id = 0;
        LOG("[rt] hub %s: no valid token, proceeding as local user", hub);
    }
    realtime::registry_register(&s->session);
    s->registered = true;

    const nghttp2_nv hdrs[] = {
        {(uint8_t*)":status", (uint8_t*)"200", 7, 3, NGHTTP2_NV_FLAG_NONE},
        {(uint8_t*)"content-type", (uint8_t*)"application/grpc", 12, 16, NGHTTP2_NV_FLAG_NONE},
        {(uint8_t*)"x-magiconion-streaminghub-version", (uint8_t*)"2", 33, 1, NGHTTP2_NV_FLAG_NONE},
        {(uint8_t*)"grpc-accept-encoding", (uint8_t*)"identity", 20, 8, NGHTTP2_NV_FLAG_NONE},
    };
    s->outbuf += realtime::framing::wrap_grpc_frame(realtime::framing::MARKER_PAYLOAD);
    nghttp2_data_provider prd;
    prd.source.ptr = s;
    prd.read_callback = stream_data_read;
    nghttp2_submit_response(s->conn->session, s->stream_id, hdrs, 4, &prd);
    LOG("[rt] hub stream opened (%s)", hub);
}

int on_frame_recv(nghttp2_session* session, const nghttp2_frame* frame, void*) {
    if (frame->hd.type == NGHTTP2_HEADERS && frame->headers.cat == NGHTTP2_HCAT_REQUEST) {
        StreamCtx* s = (StreamCtx*)nghttp2_session_get_stream_user_data(session, frame->hd.stream_id);
        if (s) begin_hub_stream(s);
    }
    return 0;
}

int on_data_chunk(nghttp2_session* session, uint8_t, int32_t stream_id, const uint8_t* data,
                  size_t len, void*) {
    StreamCtx* s = (StreamCtx*)nghttp2_session_get_stream_user_data(session, stream_id);
    if (!s || !s->hub_known) return 0;
    s->inbuf.append((const char*)data, len);
    for (auto& payload : realtime::framing::drain_grpc_frames(s->inbuf)) {
        realtime::framing::Message msg = realtime::framing::read_message(payload);
        realtime::on_client_message(s->session, msg);
    }
    return 0;
}

int on_stream_close(nghttp2_session*, int32_t stream_id, uint32_t, void* user) {
    ConnCtx* c = (ConnCtx*)user;
    auto it = c->streams.find(stream_id);
    if (it == c->streams.end()) return 0;
    StreamCtx* s = it->second;
    s->session.closed = true;
    if (s->registered) realtime::registry_unregister(&s->session);
    delete s;
    c->streams.erase(it);
    return 0;
}

void handle_connection(mbedtls_net_context client) {
    mbedtls_entropy_context entropy;
    mbedtls_ctr_drbg_context drbg;
    mbedtls_ssl_config conf;
    mbedtls_ssl_context ssl;
    mbedtls_x509_crt cert;
    mbedtls_pk_context key;
    mbedtls_entropy_init(&entropy);
    mbedtls_ctr_drbg_init(&drbg);
    mbedtls_ssl_config_init(&conf);
    mbedtls_ssl_init(&ssl);
    mbedtls_x509_crt_init(&cert);
    mbedtls_pk_init(&key);

    ConnCtx conn;
    conn.ssl = &ssl;
    nghttp2_session_callbacks* cbs = nullptr;
    bool tls_ok = false;

    const char* pers = "utsk-gd-realtime";
    do {
        if (mbedtls_ctr_drbg_seed(&drbg, mbedtls_entropy_func, &entropy,
                                  (const unsigned char*)pers, strlen(pers)) != 0) break;
        if (mbedtls_x509_crt_parse(&cert, (const unsigned char*)g_cert_pem.data(),
                                   g_cert_pem.size()) != 0) { LOG("[rt] cert parse failed"); break; }
        if (mbedtls_pk_parse_key(&key, (const unsigned char*)g_key_pem.data(), g_key_pem.size(),
                                 nullptr, 0, mbedtls_ctr_drbg_random, &drbg) != 0) {
            LOG("[rt] key parse failed"); break;
        }
        if (mbedtls_ssl_config_defaults(&conf, MBEDTLS_SSL_IS_SERVER, MBEDTLS_SSL_TRANSPORT_STREAM,
                                        MBEDTLS_SSL_PRESET_DEFAULT) != 0) break;
        mbedtls_ssl_conf_rng(&conf, mbedtls_ctr_drbg_random, &drbg);
        mbedtls_ssl_conf_authmode(&conf, MBEDTLS_SSL_VERIFY_NONE);
        if (mbedtls_ssl_conf_own_cert(&conf, &cert, &key) != 0) break;
        static const char* alpn[] = {"h2", nullptr};
        mbedtls_ssl_conf_alpn_protocols(&conf, alpn);
        if (mbedtls_ssl_setup(&ssl, &conf) != 0) break;
        mbedtls_ssl_set_bio(&ssl, &client, mbedtls_net_send, mbedtls_net_recv, nullptr);

        int r;
        while ((r = mbedtls_ssl_handshake(&ssl)) != 0) {
            if (r != MBEDTLS_ERR_SSL_WANT_READ && r != MBEDTLS_ERR_SSL_WANT_WRITE) break;
        }
        if (r != 0) { LOG("[rt] tls handshake failed (-0x%04x)", -r); break; }
        const char* neg = mbedtls_ssl_get_alpn_protocol(&ssl);
        if (!neg || strcmp(neg, "h2") != 0) { LOG("[rt] client did not negotiate h2"); break; }
        tls_ok = true;
    } while (0);

    if (tls_ok) {
        nghttp2_session_callbacks_new(&cbs);
        nghttp2_session_callbacks_set_send_callback(cbs, send_cb);
        nghttp2_session_callbacks_set_on_begin_headers_callback(cbs, on_begin_headers);
        nghttp2_session_callbacks_set_on_header_callback(cbs, on_header);
        nghttp2_session_callbacks_set_on_frame_recv_callback(cbs, on_frame_recv);
        nghttp2_session_callbacks_set_on_data_chunk_recv_callback(cbs, on_data_chunk);
        nghttp2_session_callbacks_set_on_stream_close_callback(cbs, on_stream_close);
        nghttp2_session_server_new(&conn.session, cbs, &conn);
        nghttp2_session_callbacks_del(cbs);

        const nghttp2_settings_entry iv[] = {
            {NGHTTP2_SETTINGS_MAX_CONCURRENT_STREAMS, 128},
            {NGHTTP2_SETTINGS_INITIAL_WINDOW_SIZE, 8 * 1024 * 1024},
        };
        nghttp2_submit_settings(conn.session, NGHTTP2_FLAG_NONE, iv, 2);
        nghttp2_session_set_local_window_size(conn.session, NGHTTP2_FLAG_NONE, 0, 8 * 1024 * 1024);

        uint8_t buf[16384];
        bool alive = (nghttp2_session_send(conn.session) == 0);
        while (alive) {
            if (!nghttp2_session_want_read(conn.session) &&
                !nghttp2_session_want_write(conn.session))
                break;
            int n = mbedtls_ssl_read(&ssl, buf, sizeof buf);
            if (n == MBEDTLS_ERR_SSL_WANT_READ || n == MBEDTLS_ERR_SSL_WANT_WRITE) continue;
            if (n <= 0) break;
            if (nghttp2_session_mem_recv(conn.session, buf, (size_t)n) < 0) break;
            if (nghttp2_session_send(conn.session) != 0) break;
        }
    }

    for (auto& kv : conn.streams) {
        StreamCtx* s = kv.second;
        s->session.closed = true;
        if (s->registered) realtime::registry_unregister(&s->session);
        delete s;
    }
    if (conn.session) nghttp2_session_del(conn.session);
    if (tls_ok) mbedtls_ssl_close_notify(&ssl);
    mbedtls_ssl_free(&ssl);
    mbedtls_ssl_config_free(&conf);
    mbedtls_pk_free(&key);
    mbedtls_x509_crt_free(&cert);
    mbedtls_ctr_drbg_free(&drbg);
    mbedtls_entropy_free(&entropy);
    mbedtls_net_free(&client);
}

}

void realtime_server_init() {
    const config::Realtime& rt = config::realtime();

    g_cert_pem = platform::read_file(rt.certfile);
    g_key_pem = platform::read_file(rt.keyfile);
    if (g_cert_pem.empty() || g_key_pem.empty()) {
        LOG("[rt] cert/key not found (%s / %s) -- realtime server disabled",
            rt.certfile.c_str(), rt.keyfile.c_str());
        return;
    }
    g_cert_pem.push_back('\0');
    g_key_pem.push_back('\0');

    mbedtls_net_context listen_fd;
    mbedtls_net_init(&listen_fd);
    char port_str[16];
    snprintf(port_str, sizeof port_str, "%d", rt.port);
    const char* host = rt.host.empty() ? "127.0.0.1" : rt.host.c_str();
    if (mbedtls_net_bind(&listen_fd, host, port_str, MBEDTLS_NET_PROTO_TCP) != 0) {
        LOG("[rt] bind failed on %s:%s -- realtime server disabled", host, port_str);
        return;
    }
    LOG("[rt] realtime StreamingHub listening on https://%s:%s (tls h2)", host, port_str);

    for (;;) {
        mbedtls_net_context client;
        mbedtls_net_init(&client);
        if (mbedtls_net_accept(&listen_fd, &client, nullptr, 0, nullptr) != 0) {
            mbedtls_net_free(&client);
            continue;
        }
        std::thread(handle_connection, client).detach();
    }
}
