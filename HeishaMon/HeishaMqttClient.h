#pragma once

#include <Arduino.h>
#include <PubSubClient.h>

/* PubSubClient that keeps the mqtt stream intact on a bad connection. publish() isn't virtual, so
   always pass this type around: a PubSubClient reference uses the original publish().
*/
class HeishaMqttClient : public PubSubClient {
  public:
    HeishaMqttClient() {}
    HeishaMqttClient(Client &client) : PubSubClient(client), tcp(&client) {}
    void setClient(Client &client);

    // false when not sent. Closes the connection after a partial write
    bool publish(const char* topic, const char* payload, bool retained = false);
    bool publish(const char* topic, const uint8_t* payload, unsigned int length, bool retained = false);

    // for messages that can wait or be left out: false when there is no room, without blocking loop()
    bool publishIfRoom(const char* topic, const char* payload, bool retained = false);
    bool hasRoom(size_t bytes);

    unsigned int publishFails = 0;
    unsigned long lastFailMs = 0; // how long the last failed publish took
    unsigned int lastFailBytes = 0;
    char lastFailTopic[64] = "";  // without the first level of the base topic
    unsigned int fullCount = 0;   // times a message had to wait because the send buffer was full
    unsigned long longestFull = 0; // ms
    void fullEnded();

  private:
    unsigned long fullSince = 0;  // 0 = there is room
    Client *tcp = nullptr;
};
