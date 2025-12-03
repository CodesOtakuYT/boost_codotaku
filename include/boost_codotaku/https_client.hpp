#pragma once
#include <map>
#include <boost/asio.hpp>
#include <boost/asio/ssl.hpp>
#include <boost/beast.hpp>
#include <boost/url.hpp>
#include <boost/json.hpp>
#include <boost/asio/experimental/awaitable_operators.hpp>
#include <chrono>

using namespace boost::asio::experimental::awaitable_operators;

namespace asio = boost::asio;
namespace urls = boost::urls;
namespace beast = boost::beast;
namespace json = boost::json;

namespace ssl = asio::ssl;
namespace http = beast::http;
using tcp = asio::ip::tcp;

class HttpException final : public std::runtime_error {
public:
    http::status status_;
    std::string reason_;

    HttpException(http::status status, std::string reason);
};

class TimeoutException final : public std::runtime_error {
public:
    explicit TimeoutException(const std::string &msg = "Request timed out")
        : std::runtime_error(msg) {
    }
};


class HttpsClient {
public:
    HttpsClient(asio::any_io_executor executor, ssl::context &ssl_context, bool skip_verify = false);

    void close();

    template<typename Request, typename ResponseBody>
    asio::awaitable<http::response<ResponseBody> > send_request(
        const urls::url &url,
        Request &request,
        const std::map<std::string, std::string> &headers = {},
        const std::chrono::steady_clock::duration timeout = std::chrono::seconds(30)) {
        request.set(http::field::host, url.host());
        co_await ensure_connected(url.host());

        for (const auto &[key, value]: headers)
            request.set(key, value);
        if (!request.count(http::field::user_agent))
            request.set(http::field::user_agent, "Beast");
        if (!request.count(http::field::connection))
            request.set(http::field::connection, "keep-alive");

        beast::flat_buffer buffer;
        http::response<ResponseBody> response;

        auto http_coro = [&]() -> asio::awaitable<void> {
            co_await http::async_write(stream_, request);
            co_await http::async_read(stream_, buffer, response);
            co_return;
        };

        auto timeout_coro = [&]() -> asio::awaitable<void> {
            asio::steady_timer timer(stream_.get_executor(), timeout);
            co_await timer.async_wait();
            beast::error_code ec;
            stream_.lowest_layer().cancel(ec);
            throw TimeoutException();
        };

        co_await (http_coro() || timeout_coro());

        if (response.result() < http::status::ok || response.result() >= http::status::multiple_choices) {
            close();
            throw HttpException(response.result(), response.reason());
        }

        co_return response;
    }


    template<typename ResponseBody = http::string_body>
    asio::awaitable<http::response<ResponseBody> > get(const urls::url &url,
                                                       const std::map<std::string, std::string> &headers = {},
                                                       const std::chrono::steady_clock::duration timeout =
                                                               std::chrono::seconds(30)) {
        http::request<http::empty_body> request{http::verb::get, url.encoded_target(), 11};
        co_return co_await send_request<decltype(request), ResponseBody>(url, request, headers, timeout);
    }


    template<typename T = json::value>
    asio::awaitable<T> get_json(const urls::url &url,
                                const std::map<std::string, std::string> &headers = {},
                                const std::chrono::steady_clock::duration timeout = std::chrono::seconds(30)) {
        auto response = co_await get(url, headers, timeout);
        const auto json_value = json::parse(response.body());
        co_return json::value_to<T>(json_value);
    }

    template<typename RequestBody, typename ResponseBody = http::string_body>
    asio::awaitable<http::response<ResponseBody> > post(
        const urls::url &url,
        const RequestBody::value_type &body,
        const std::map<std::string, std::string> &headers = {},
        const std::chrono::steady_clock::duration timeout = std::chrono::seconds(30)) {
        http::request<RequestBody> request{http::verb::post, url.encoded_target(), 11};
        request.body() = body;
        request.prepare_payload();
        co_return co_await send_request<decltype(request), ResponseBody>(url, request, headers, timeout);
    }

    template<typename T = json::value>
    asio::awaitable<T> post_json(const urls::url &url,
                                 const json::value &body_json,
                                 const std::map<std::string, std::string> &headers = {},
                                 const std::chrono::steady_clock::duration timeout = std::chrono::seconds(30)
    ) {
        const std::string body_str = json::serialize(body_json);
        auto response = co_await post<http::string_body, http::string_body>(url, body_str, headers, timeout);
        const auto json_value = json::parse(response.body());
        co_return json::value_to<T>(json_value);
    }

private:
    asio::awaitable<void> ensure_connected(const std::string &host);

    bool skip_verify_ = false;
    tcp::resolver resolver_;
    ssl::stream<tcp::socket> stream_;
    std::string connected_host_;
};
