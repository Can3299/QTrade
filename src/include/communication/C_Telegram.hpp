#pragma once
#include <string>
#include <vector>
#include <curl/curl.h>
#include "json.hpp"

using json = nlohmann::json;


namespace comm {
    extern std::string GlobalAPIUrlWithToken;  // https://api.telegram.org/bot + <BOT-TOKEN>

    // https://core.telegram.org/bots/api#update
    struct result {
        int64_t update_id = 0;

        struct message {
            struct fromST {
                int64_t id = 0;
                bool is_bot = false;
                std::string first_name = "";
                std::string username = "";
                std::string language_code = "";
            };
            struct chatST {
                int64_t id = 0;
                std::string title = "";
                std::string first_name = "";
                std::string username = "";
                bool is_forum = false;
                std::string type = "";
            };
            struct entitiesST {
                int64_t offset = 0;
                int64_t length = 0;
                std::string type;
            };

            int64_t message_id = 0;
            int64_t date = 0;
            int64_t message_thread_id = 0;
            std::string text = "";
            bool is_topic_message = false;


            fromST from;
            chatST chat;
            entitiesST entities;
            std::vector<entitiesST> entity;
        } message;
        
    };


    // cURL callback
    size_t WriteCallback(void* contents, size_t size, size_t nmemb, void* userp) {
        ((std::string*)userp)->append((char*)contents, size * nmemb);
        return size * nmemb;
    }


    std::vector<result> getUpdates(int64_t& lastUpdateId, const std::string APIUrl = GlobalAPIUrlWithToken) {
        // GET request
        std::vector<result> results;
        CURL* curl = curl_easy_init();
        std::string readBuffer;

        if (curl) {
            std::string url = APIUrl + "/getUpdates?timeout=5&offset=" + std::to_string(lastUpdateId + 1);
            curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
            curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteCallback);
            curl_easy_setopt(curl, CURLOPT_WRITEDATA, &readBuffer);
            CURLcode res = curl_easy_perform(curl);
            if (res != CURLE_OK) {
                return results;
                //return curl_easy_strerror(res);
            }
            curl_easy_cleanup(curl);
        }

        if (readBuffer.empty()) {
            return results;
        }


        auto j = json::parse(readBuffer, nullptr, false);
        if (j.is_discarded() || !j.contains("result")) {
            return results;
        }

        for (auto& update : j["result"]) {
            result r;


            r.update_id = update["update_id"].get<int64_t>();

            if (update.contains("message")) {
                auto msg = update["message"];
                r.message.message_id = msg.value("message_id", 0LL);
                r.message.date = msg.value("date", 0LL);
                r.message.message_thread_id = msg.value("message_thread_id", 0LL);
                r.message.text = msg.value("text", "");
                r.message.is_topic_message = msg.value("is_topic_message", false);

                if (msg.contains("from")) {
                    auto from = msg["from"];
                    r.message.from.id = from.value("id", 0LL);
                    r.message.from.is_bot = from.value("is_bot", false);
                    r.message.from.first_name = from.value("first_name", "");
                    r.message.from.username = from.value("username", "");
                    r.message.from.language_code = from.value("language_code", "");
                }

                if (msg.contains("chat")) {
                    auto chat = msg["chat"];
                    r.message.chat.id = chat.value("id", 0LL);
                    r.message.chat.title = chat.value("title", "");
                    r.message.chat.first_name = chat.value("first_name", "");
                    r.message.chat.username = chat.value("username", "");
                    r.message.chat.is_forum = chat.value("is_forum", false);
                    r.message.chat.type = chat.value("type", "");
                }

                if (msg.contains("entities")) {
                    for (const auto& entty : msg["entities"]) {
                        result::message::entitiesST entitiy;

                        entitiy.offset = entty.value("offset", 0LL);
                        entitiy.length = entty.value("length", 0LL);
                        entitiy.type = entty.value("type", "");


                        r.message.entity.push_back(entitiy);
                    }
                }
            }

        
        results.push_back(r);
        }


        return results;
    }


    bool sendMessage(const std::string& text, const result& chat, std::string optionalParameters = "", const std::string APIUrl = GlobalAPIUrlWithToken) {
        // POST request
        CURL* curl = curl_easy_init(); 

        if (!curl) {
            return false;
        }


        std::string url = APIUrl + "/sendMessage";
        std::string postFields = "chat_id=" + std::to_string(chat.message.chat.id) + "&text=" + text + optionalParameters;

        curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
        curl_easy_setopt(curl, CURLOPT_POSTFIELDS, postFields.c_str());
        CURLcode res = curl_easy_perform(curl);
        if (res != CURLE_OK) {
            //return curl_easy_strerror(res);
            return false;

        }
        curl_easy_cleanup(curl);


        return true;
    }
}