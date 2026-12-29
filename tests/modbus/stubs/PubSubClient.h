#pragma once
class Client {};
class PubSubClient {
 public:
  PubSubClient() {}
  PubSubClient(Client&) {}
};
