#pragma once

#include <json/json.h>
#include <string>

namespace services
{
    struct ServiceResult
    {
        bool        success;
        std::string errorMessage;
        Json::Value data;

        // Constructors for convenience
        ServiceResult() : success(false), errorMessage(""), data(Json::objectValue) {}

        // Success factory method (Logger removed)
        static ServiceResult createSuccess(const Json::Value &resultData = Json::objectValue)
        {
            ServiceResult result;
            result.success = true;
            result.data    = resultData;
            return result;
        }

        // Error factory method (Logger removed)
        static ServiceResult createError(const std::string &message)
        {
            ServiceResult result;
            result.success      = false;
            result.errorMessage = message;
            return result;
        }
    };

}  // namespace services
