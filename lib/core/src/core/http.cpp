#if defined(ARDUINO)

#include "core/http.h"

#include <algorithm>

#include <Arduino.h>
#include <HTTPClient.h>
#include <Network.h>
#include <NetworkClientSecure.h>

#include "core/body_reader.h"
#include "core/fetch_checkpoint.h"
#include "core/syslog.h"
#include "core/url.h"

namespace core {

namespace {

// The TLS connection as the source of core/body_reader.h: reads what has
// arrived, up to the block size.
class ClientSource : public ByteSource {
 public:
  explicit ClientSource(Client& client) : client_(client) {}
  int read(uint8_t* data, size_t size) override {
    const int ready = client_.available();
    if (ready > 0) {
      const int n = client_.read(data, std::min(size, static_cast<size_t>(ready)));
      return n > 0 ? n : 0;
    }
    return client_.connected() ? 0 : -1;
  }
  uint32_t nowMs() override { return millis(); }
  void pause() override { delay(1); }

 private:
  Client& client_;
};

// The body as a Stream for ArduinoJson.
class HttpBodyStream : public Stream {
 public:
  explicit HttpBodyStream(BodyReader& body) : body_(body) {}
  int read() override {
    const int c = peek();
    peeked_ = -1;
    return c;
  }
  int peek() override {
    if (peeked_ < 0 && !body_.finished()) peeked_ = body_.next();
    return peeked_;
  }
  int available() override { return (peeked_ >= 0 || !body_.finished()) ? 1 : 0; }
  size_t write(uint8_t) override { return 0; }

 private:
  BodyReader& body_;
  int peeked_ = -1;
};

// Common part of the requests: TLS with the certificate bundle, timeouts,
// HTTP/1.0 (no chunks if the server honours it). read gets the body of a
// response with status 200.
void configure(NetworkClientSecure& client, HTTPClient& http) {
  client.useBuiltinCACertBundle();  // certificate check with the core's CA bundle
  client.setHandshakeTimeout(kHttpTimeoutMs / 1000);
  http.setConnectTimeout(kHttpTimeoutMs);
  http.setTimeout(kHttpTimeoutMs);
  http.useHTTP10(true);  // no chunks if the server honours it
}

// Why a request failed, for the system log (core/syslog.h): fixed texts of
// the firmware and its libraries and numbers only, never the URL.
void noteProblem(NetworkClientSecure& client, const HttpResult& r) {
  if (r.status > 0 && r.status != 200) {
    noteFetchProblem("HTTP %d", r.status);
  } else if (r.timed_out) {
    noteFetchProblem("timed out after %u bytes", static_cast<unsigned>(r.bytes));
  } else if (!r.error.empty()) {
    noteFetchProblem("%s", r.error.c_str());
  } else if (r.status < 0) {
    // E.g. a failed TLS handshake or certificate check (mbedTLS text).
    char tls[48] = "";
    client.lastError(tls, sizeof(tls));
    noteFetchProblem("%s%s%s", HTTPClient::errorToString(r.status).c_str(), tls[0] ? ": " : "",
                     tls);
  } else {
    noteFetchProblem("HTTP %d", r.status);
  }
}

// limit_ms, max_bytes: see HttpBodyStream (0: none). With post a POST
// instead of a GET.
bool get(const std::string& url, bool follow_redirects, uint32_t limit_ms, size_t max_bytes,
         const std::function<bool(HttpBodyStream&, BodyReader&, HttpResult&)>& read,
         HttpResult* result, const JsonPost* post = nullptr) {
  HttpResult r;
  clearRetryAfter();  // only the last request of a fetch counts
  NetworkClientSecure client;
  HTTPClient http;
  configure(client, http);
  if (follow_redirects) http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
  const char* header_keys[] = {"Transfer-Encoding", "Retry-After"};
  http.collectHeaders(header_keys, 2);

  // The name is looked up first on its own, so the log can tell the name
  // lookup from the connection (phases); the network library then
  // finds the address in the DNS cache.
  const uint32_t start_ms = millis();
  const uint32_t held_start_ms = fetchHeldMs();  // checkpoints do not count (phases)
  const std::string host = urlHost(url);
  IPAddress address;
  const bool resolved = host.empty() || Network.hostByName(host.c_str(), address) == 1;
  const uint32_t dns_ms = millis() - start_ms;
  uint32_t connect_ms = 0;
  uint32_t read_ms = 0;
  bool ok = false;
  if (!resolved) {
    r.status = -1;
    r.error = "DNS failed";
  } else if (!http.begin(client, url.c_str())) {
    r.status = -1;
  } else {
    if (post != nullptr) {
      http.addHeader("Content-Type", "application/json");
      for (const auto& [name, value] : post->headers) {
        http.addHeader(name.c_str(), value.c_str());
      }
      r.status = http.POST(post->body.c_str());
    } else {
      r.status = http.GET();
    }
    connect_ms = millis() - start_ms - dns_ms;
    if (r.status == 200) {
      ClientSource source(client);
      BodyLimits limits;
      limits.length = http.getSize();
      limits.chunked = http.header("Transfer-Encoding").equalsIgnoreCase("chunked");
      limits.idle_ms = kHttpTimeoutMs;
      limits.limit_ms = limit_ms;
      limits.start_ms = start_ms;  // the limit counts from the start of the request
      limits.max_bytes = max_bytes;
      BodyReader reader(source, limits);
      HttpBodyStream body(reader);
      ok = read(body, reader, r);
      r.bytes = reader.bytes();
      r.timed_out = reader.timedOut();
      if (reader.tooLong() || reader.tooLarge()) {
        ok = false;
        r.error = reader.tooLong() ? "took too long" : "response too large";
      } else if (reader.incomplete()) {
        ok = false;
        r.error = "incomplete answer";
      }
      read_ms = millis() - start_ms - dns_ms - connect_ms - (fetchHeldMs() - held_start_ms);
    }
    if (r.status > 0 && r.status != 200) {
      // For the log line of the failed fetch (limits such as 429/509).
      noteRetryAfter(http.hasHeader("Retry-After") ? http.header("Retry-After").c_str() : nullptr);
    }
    if (r.status == 429) {
      noteFetchPause(kTooManyRequestsPauseS);  // too many requests: wait, do not retry soon
    }
    http.end();
  }
  noteFetchTimes(dns_ms, connect_ms, read_ms, static_cast<uint32_t>(r.bytes));
  if (!ok) {
    // No URL in the log: it may contain secrets (e.g. a private iCal address).
    Serial.printf("HTTP: request failed, status %d%s%s%s\n", r.status,
                  r.timed_out ? ", timed out" : "", r.error.empty() ? "" : ", ", r.error.c_str());
    noteProblem(client, r);
  }
  if (result != nullptr) *result = r;
  return ok;
}

}  // namespace

bool fetchJsonStream(const std::string& url, JsonDocument& doc, const JsonDocument& filter,
                     HttpResult* result, const JsonPost* post) {
  return get(
      url, false, kJsonLimitMs, kMaxJsonBytes,
      [&](HttpBodyStream& body, BodyReader&, HttpResult& r) {
        const DeserializationError error =
            deserializeJson(doc, body, DeserializationOption::Filter(filter));
        if (error) r.error = std::string("JSON ") + error.c_str();
        return !error;
      },
      result, post);
}

bool fetchStream(const std::string& url, const BodySink& sink, size_t max_bytes, HttpResult* result,
                 const std::function<void(int64_t length)>& on_length) {
  return get(
      url, true, 0, 0,  // the caller limits the size (max_bytes) and time (sink)
      [&](HttpBodyStream&, BodyReader& body, HttpResult& r) {
        if (on_length) on_length(body.length());
        char buffer[512];
        size_t total = 0;
        while (true) {
          size_t n = 0;
          int c = -1;
          while (n < sizeof(buffer) && (c = body.next()) >= 0) buffer[n++] = static_cast<char>(c);
          total += n;
          if (total > max_bytes) {
            r.error = "response too large";
            return false;
          }
          if (n > 0 && !sink(buffer, n)) {
            r.error = "stopped by the reader";
            return false;
          }
          // A body without length ends with the connection; one that stops
          // arriving or is cut off is incomplete.
          if (c < 0) return !body.timedOut() && !body.incomplete();
        }
      },
      result);
}

int fetchRedirect(const std::string& url, std::string& location) {
  location.clear();
  NetworkClientSecure client;
  HTTPClient http;
  configure(client, http);
  http.setFollowRedirects(HTTPC_DISABLE_FOLLOW_REDIRECTS);
  if (!http.begin(client, url.c_str())) return -1;
  const int status = http.GET();
  location = http.getLocation().c_str();
  http.end();
  if (status <= 0) Serial.printf("HTTP: request failed, status %d\n", status);
  return status;
}

}  // namespace core

#endif
