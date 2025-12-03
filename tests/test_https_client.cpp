#include "boost_codotaku/https_client.hpp"
#include <gtest/gtest.h>
#include <iostream>

TEST(HttpsClientTest, GetJson) {
    asio::io_context io_context;
    ssl::context ssl_ctx(ssl::context::tls_client);
    ssl_ctx.set_default_verify_paths();

    HttpsClient client(io_context.get_executor(), ssl_ctx);

    asio::co_spawn(io_context,
                   [&client]() -> asio::awaitable<void> {
                       urls::url url("https://jsonplaceholder.typicode.com/todos/1");
                       auto json_response = co_await client.get_json<>(url);

                       EXPECT_TRUE(json_response.is_object());
                       auto &obj = json_response.as_object();

                       EXPECT_TRUE(obj.contains("id"));
                       EXPECT_EQ(obj["id"].as_int64(), 1);

                       co_return;
                   },
                   [](std::exception_ptr ep) {
                       if (ep) {
                           try { std::rethrow_exception(ep); } catch (const std::exception &e) {
                               FAIL() << "Exception: " << e.what();
                           }
                       }
                   }
    );

    io_context.run();
}

TEST(HttpsClientTest, PostJson) {
    asio::io_context io_context;
    ssl::context ssl_ctx(ssl::context::tls_client);
    ssl_ctx.set_default_verify_paths();

    HttpsClient client(io_context.get_executor(), ssl_ctx);

    asio::co_spawn(io_context,
                   [&client]() -> asio::awaitable<void> {
                       urls::url url("https://jsonplaceholder.typicode.com/posts");
                       json::value body_json = {
                           {"title", "Test"},
                           {"body", "Test body"},
                           {"userId", 42}
                       };

                       auto response_json = co_await client.post_json<>(url, body_json);
                       EXPECT_TRUE(response_json.is_object());
                       auto &obj = response_json.as_object();

                       // jsonplaceholder returns only "id"
                       EXPECT_TRUE(obj.contains("id"));
                       EXPECT_GT(obj["id"].as_int64(), 0);

                       co_return;
                   },
                   [](std::exception_ptr ep) {
                       if (ep) {
                           try { std::rethrow_exception(ep); } catch (const std::exception &e) {
                               FAIL() << "Exception: " << e.what();
                           }
                       }
                   }
    );

    io_context.run();
}
