#include "ras_mqtt_client.h"
#include <iostream>
#include <cstring>

#include "mqtt_logger.h"
RasMqttClient::RasMqttClient(const std::string& host ,
                             const std::string& clientId,
                             const std::string& username,
                             const std::string& password)
    : clientId_(clientId),
      username_(username),
      password_(password),
      client_(nullptr),
      connected_(false)
{
    address_ = host;

    int rc = MQTTAsync_create(&client_, address_.c_str(), clientId_.c_str(), MQTTCLIENT_PERSISTENCE_NONE, nullptr);
    if (rc != MQTTASYNC_SUCCESS) {
        MQTT_LOG_ERROR<<"[MQTT] Failed to create client, rc=" << rc ;
        throw std::runtime_error("Failed to create MQTTAsync client");
    }

    MQTTAsync_setCallbacks(client_, this, connectionLost, messageArrived, nullptr);
}

RasMqttClient::~RasMqttClient() {
    disconnect();
    if (client_) {
        MQTTAsync_destroy(&client_);
        client_ = nullptr;
    }
}

bool RasMqttClient::connect() {
    MQTTAsync_connectOptions connOpts = MQTTAsync_connectOptions_initializer;
    connOpts.keepAliveInterval = 20;
    connOpts.cleansession = 1;
    connOpts.username = username_.c_str();
    connOpts.password = password_.c_str();
    connOpts.onSuccess = onConnectSuccess;
    connOpts.onFailure = onConnectFailure;
    connOpts.context = this;

    int rc = MQTTAsync_connect(client_, &connOpts);
    if (rc != MQTTASYNC_SUCCESS) {
        MQTT_LOG_ERROR<<"[MQTT] Failed to start connect, rc=" << rc ;
        return false;
    }

    // 等待连接成功或失败
    std::unique_lock<std::mutex> lock(connMutex_);
    if (!connCond_.wait_for(lock, std::chrono::seconds(10), [this]() { return connected_; })) {
        MQTT_LOG_ERROR<< "[MQTT] Connect timeout";
        return false;
    }
    MQTT_LOG_INFO << "[MQTT] Connected to " << address_ ;
    return true;
}

void RasMqttClient::disconnect() {
    if (!client_) return;
    if (!connected_) return;

    MQTTAsync_disconnectOptions discOpts = MQTTAsync_disconnectOptions_initializer;
    discOpts.onSuccess = nullptr;
    discOpts.context = this;

    int rc = MQTTAsync_disconnect(client_, &discOpts);
    if (rc != MQTTASYNC_SUCCESS) {
        MQTT_LOG_ERROR << "[MQTT] Failed to disconnect, rc=" << rc ;
    } else {
        MQTT_LOG_INFO << "[MQTT] Disconnected";
    }

    {
        std::lock_guard<std::mutex> lock(connMutex_);
        connected_ = false;
    }
}

bool RasMqttClient::subscribe(const std::string& topic, int qos) {
    if (!connected_) {
        MQTT_LOG_ERROR << "[MQTT] Not connected, subscribe failed" ;
        return false;
    }

    if (subscribedTopics_.count(topic)>0) {
        MQTT_LOG_INFO <<"[MQTT] topic:"<<topic<< " is sub before";
            return true; // 已经订阅过
    }
    MQTTAsync_responseOptions opts = MQTTAsync_responseOptions_initializer;
    opts.onSuccess = onSubscribeSuccess;
    opts.onFailure = onSubscribeFailure;
    opts.context = this;

    int rc = MQTTAsync_subscribe(client_, topic.c_str(), qos, &opts);
    if (rc != MQTTASYNC_SUCCESS) {
        MQTT_LOG_ERROR << "[MQTT] Failed to start subscribe, rc=" << rc ;
        return false;
    }
    subscribedTopics_.insert(topic);
    MQTT_LOG_INFO << "[MQTT] Subscribing to topic: " << topic ;
    return true;
}

bool RasMqttClient::publish(const std::string& topic, const std::string& payload, int qos, bool retained) {
    if (!connected_) {
        MQTT_LOG_ERROR << "[MQTT] Not connected, publish failed" ;
        return false;
    }

    MQTTAsync_responseOptions opts = MQTTAsync_responseOptions_initializer;
    opts.onSuccess = onSendSuccess;
    opts.onFailure = onSendFailure;
    opts.context = this;

    int rc = MQTTAsync_send(client_, topic.c_str(), static_cast<int>(payload.size()), payload.data(), qos, retained, &opts);
    if (rc != MQTTASYNC_SUCCESS) {
        MQTT_LOG_ERROR << "[MQTT] Failed to start publish, rc=" << rc ;
        return false;
    }
    MQTT_LOG_DEBUG << "[MQTT] pub topic "<<topic;
    return true;
}

void RasMqttClient::setMessageCallback(MessageCallback cb) {
    messageCallback_ = std::move(cb);
}

void RasMqttClient::setMessageCallback(const std::string &topic, MessageCallback cb)
{
    // std::lock_guard<std::mutex> lock(cabMutex_);
    topicCallbacks_[topic] = std::move(cb);
}

void RasMqttClient::onConnectSuccess(void* context, MQTTAsync_successData* response) {
    RasMqttClient* self = static_cast<RasMqttClient*>(context);
    {
        std::lock_guard<std::mutex> lock(self->connMutex_);
        self->connected_ = true;
    }
    self->connCond_.notify_one();

    MQTT_LOG_INFO << "[MQTT] Connection succeeded";
}

void RasMqttClient::onConnectFailure(void* context, MQTTAsync_failureData* response) {
    RasMqttClient* self = static_cast<RasMqttClient*>(context);
    {
        std::lock_guard<std::mutex> lock(self->connMutex_);
        self->connected_ = false;
    }
    self->connCond_.notify_one();

    MQTT_LOG_ERROR << "[MQTT] Connection failed, rc=" << (response ? response->code : -1) ;
}

void RasMqttClient::onSubscribeSuccess(void* context, MQTTAsync_successData* response) {
    MQTT_LOG_INFO << "[MQTT] Subscribe succeeded" ;
}

void RasMqttClient::onSubscribeFailure(void* context, MQTTAsync_failureData* response) {
    MQTT_LOG_ERROR << "[MQTT] Subscribe failed, rc=" << (response ? response->code : -1) ;
}

void RasMqttClient::onSendSuccess(void* context, MQTTAsync_successData* response) {
    MQTT_LOG_INFO << "[MQTT] Message published successfully" ;
}

void RasMqttClient::onSendFailure(void* context, MQTTAsync_failureData* response) {
    MQTT_LOG_ERROR << "[MQTT] Message publish failed, rc=" << (response ? response->code : -1) ;
}

int RasMqttClient::messageArrived(void* context, char* topicName, int topicLen, MQTTAsync_message* message) {
    RasMqttClient* self = static_cast<RasMqttClient*>(context);
    std::string topic;
    if (topicLen > 0) {
        topic.assign(topicName, topicLen);
    } else {
        topic = topicName;
    }

    std::string payload(static_cast<char*>(message->payload), message->payloadlen);

    // if (self->messageCallback_) {
    //     self->messageCallback_(topic, payload);
    // }
    //使用对应topic的
    MQTT_LOG_INFO <<"[MQTT] receive cb "<<topic;
    {
        // std::lock_guard<std::mutex> lock(self->cabMutex_);
        auto it = self->topicCallbacks_.find(topic);
        if (it != self->topicCallbacks_.end()) {
            it->second(topic, payload);
        }
        else{
            MQTT_LOG_ERROR<<"[MQTT] topic "<<topic<<" can not find callback fun";
        }
    }

    MQTTAsync_freeMessage(&message);
    MQTTAsync_free(topicName);

    return 1;  // 表示消息已处理
}

void RasMqttClient::connectionLost(void* context, char* cause) {
    RasMqttClient* self = static_cast<RasMqttClient*>(context);
    {
        std::lock_guard<std::mutex> lock(self->connMutex_);
        self->connected_ = false;
    }
    MQTT_LOG_ERROR << "[MQTT] Connection lost, cause: " << (cause ? cause : "unknown") ;
}
