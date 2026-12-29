#include "HeishaMqttClient.h"
#include "webfunctions.h" // TLS_SUPPORT

void HeishaMqttClient::setClient(Client &client) {
  tcp = &client;
  PubSubClient::setClient(client);
}

bool HeishaMqttClient::publish(const char* topic, const char* payload, bool retained) {
  return publish(topic, (const uint8_t*)payload, strlen(payload), retained);
}

/* PubSubClient returns false after a short write, which leaves half a packet on the wire. MQTT can't
   find the next packet in that stream anymore, so close the connection and let loop() reconnect.
   Also when nothing was sent at all: the link is stuck, and every next publish would block as well.
*/
bool HeishaMqttClient::publish(const char* topic, const uint8_t* payload, unsigned int length, bool retained) {
  unsigned long start = millis();
  if (PubSubClient::publish(topic, payload, length, retained)) return true;
  if (!connected()) return false; // not a new failure, the connection was already down
  publishFails++;
  lastFailMs = millis() - start;
  lastFailBytes = strlen(topic) + length;
  const char *name = strchr(topic, '/');
  strlcpy(lastFailTopic, name ? name + 1 : topic, sizeof(lastFailTopic));
  // a message that doesn't fit in the mqtt buffer is refused before anything is written
  if (getBufferSize() < (MQTT_MAX_HEADER_SIZE + 2 + strlen(topic) + length)) return false;
  // not disconnect(): that sends a packet, which would end up in the unfinished one and can block again
  tcp->stop();
  return false;
}

bool HeishaMqttClient::publishIfRoom(const char* topic, const char* payload, bool retained) {
  if (!connected() || !hasRoom(strlen(topic) + strlen(payload))) return false;
  return publish(topic, payload, retained);
}

/* When a message doesn't fit in the tcp send buffer, write() waits up to 5 seconds for acks. Some
   room is left for a ping, and a message larger than the whole buffer may go when that is empty.
*/
bool HeishaMqttClient::hasRoom(size_t bytes) {
#if defined(ESP8266) && !defined(TLS_SUPPORT)
  size_t needed = bytes + MQTT_MAX_HEADER_SIZE + 2 + 64;
  if (needed > TCP_SND_BUF) needed = TCP_SND_BUF;
  if ((size_t)tcp->availableForWrite() >= needed) {
    fullEnded();
    return true;
  }
  if ((fullSince == 0) && connected()) {
    fullSince = millis();
    fullCount++;
  }
  return false;
#else
  return true;
#endif
}

void HeishaMqttClient::fullEnded() {
  if (fullSince == 0) return;
  unsigned long took = millis() - fullSince;
  if (took > longestFull) longestFull = took;
  fullSince = 0;
}
