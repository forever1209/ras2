
#ifndef __ras_base_logger_logger_h
#define __ras_base_logger_logger_h
#include <memory>
#include <sstream>
#include <string>
#include <iostream>
namespace ras
{
    class Logger
    {
        public:
        virtual inline bool IsEnable(int severity) const = 0;
        
        virtual inline void SetLevel(int severity) = 0;

        virtual ~Logger() = default;

        virtual void Trace(const std::string& msg) = 0;

        virtual void Debug(const std::string& msg) = 0;

        virtual void Info(const std::string& msg) = 0;

        virtual void Warn(const std::string& msg) = 0;

        virtual void Error(const std::string& msg) = 0;

        virtual void Critical(const std::string& msg) = 0;

        virtual void FlushOn(int severity) = 0;

        Logger() = default;
        
        protected:
        int severity_;
    };

    class LoggerMessage {
    public:
    LoggerMessage(const std::shared_ptr<Logger> logger, int severity)
        : logger_(logger), severity_(severity) {}

    std::ostringstream& stream() { return message_; }

    ~LoggerMessage();

    private:
    std::shared_ptr<Logger> logger_;
    int severity_;
    std::ostringstream message_;  // Save the message with stream format.
    };

} // namespace ras

#endif