#ifndef RAS_MQTT_CLIENT_H
#define RAS_MQTT_CLIENT_H

#include <string>
#include <functional>
#include <mutex>
#include <condition_variable>
#include <unordered_map>
#include <unordered_set>
#include <MQTTAsync.h>

class RasMqttClient {
public:
    using MessageCallback = std::function<void(const std::string& topic, const std::string& payload)>;

    RasMqttClient(const std::string& host,
                  const std::string& clientId,
                  const std::string& username,
                  const std::string& password);

    ~RasMqttClient();

    bool connect();
    void disconnect();

    bool subscribe(const std::string& topic, int qos = 1);
    bool publish(const std::string& topic, const std::string& payload, int qos = 1, bool retained = false);

    void setMessageCallback(MessageCallback cb);
    void setMessageCallback(const std::string& topic, MessageCallback cb);

private:
    static void onConnectSuccess(void* context, MQTTAsync_successData* response);
    static void onConnectFailure(void* context, MQTTAsync_failureData* response);

    static void onSubscribeSuccess(void* context, MQTTAsync_successData* response);
    static void onSubscribeFailure(void* context, MQTTAsync_failureData* response);

    static void onSendSuccess(void* context, MQTTAsync_successData* response);
    static void onSendFailure(void* context, MQTTAsync_failureData* response);

    static int messageArrived(void* context, char* topicName, int topicLen, MQTTAsync_message* message);
    static void connectionLost(void* context, char* cause);

    void notifyConnected();
    void notifyDisconnected();

private:
    std::string clientId_;
    std::string address_;
    std::string username_;
    std::string password_;

    MQTTAsync client_;

    //通用版本
    MessageCallback messageCallback_;
    std::unordered_map<std::string, MessageCallback> topicCallbacks_;
    std::unordered_set<std::string> subscribedTopics_;


    std::mutex connMutex_;
    std::mutex cabMutex_;
    std::condition_variable connCond_;
    bool connected_;
};

#endif
