#include "DiffService.h"
#include "ServiceResult.h"
#include "diff/DiffTreeWasm.h"

#include <emscripten/bind.h>
#include <emscripten/val.h>
#include <json/json.h>
#include <string>

using namespace emscripten;

// Convert Json::Value to JavaScript object
val jsonToVal(const Json::Value& json) {
    Json::StreamWriterBuilder builder;
    builder["indentation"] = "";
    std::string jsonString = Json::writeString(builder, json);
    return val::global("JSON").call<val>("parse", jsonString);
}

// Convert JavaScript object to Json::Value
Json::Value valToJson(const val& jsObj) {
    std::string jsonString = val::global("JSON").call<val>("stringify", jsObj).as<std::string>();
    Json::CharReaderBuilder builder;
    Json::Value json;
    std::string errors;
    std::istringstream stream(jsonString);
    Json::parseFromStream(builder, stream, &json, &errors);
    return json;
}

// Wrapper for diffFiles - returns JavaScript object
val diffFiles(const std::string& contentA,
              const std::string& contentB,
              const std::string& nameA,
              const std::string& nameB)
{
    val jsResult = val::object();

    try {
        auto result = services::DiffService::diff(contentA, contentB, nameA, nameB);
        jsResult.set("success", result.success);
        jsResult.set("errorMessage", result.errorMessage);
        jsResult.set("data", jsonToVal(result.data));
    } catch (const std::exception& e) {
        jsResult.set("success", false);
        jsResult.set("errorMessage", std::string("Exception: ") + e.what());
        jsResult.set("data", val::object());
    } catch (...) {
        jsResult.set("success", false);
        jsResult.set("errorMessage", "Unknown exception occurred");
        jsResult.set("data", val::object());
    }

    return jsResult;
}

// Wrapper for diffDirectories - receives JavaScript array of file objects
val diffDirectories(const val& filesAArray,
                    const val& filesBArray,
                    const std::string& nameA,
                    const std::string& nameB)
{
    // Convert JavaScript arrays to C++ vectors
    std::vector<treediff::FileInfo> filesA;
    std::vector<treediff::FileInfo> filesB;

    unsigned int lengthA = filesAArray["length"].as<unsigned int>();
    for (unsigned int i = 0; i < lengthA; ++i) {
        val fileObj = filesAArray[i];
        treediff::FileInfo info;
        info.path = fileObj["path"].as<std::string>();
        info.content = fileObj["content"].as<std::string>();

        // Hash is optional
        if (fileObj.hasOwnProperty("hash")) {
            info.hash = fileObj["hash"].as<std::string>();
        }

        filesA.push_back(info);
    }

    unsigned int lengthB = filesBArray["length"].as<unsigned int>();
    for (unsigned int i = 0; i < lengthB; ++i) {
        val fileObj = filesBArray[i];
        treediff::FileInfo info;
        info.path = fileObj["path"].as<std::string>();
        info.content = fileObj["content"].as<std::string>();

        // Hash is optional
        if (fileObj.hasOwnProperty("hash")) {
            info.hash = fileObj["hash"].as<std::string>();
        }

        filesB.push_back(info);
    }

    // Call C++ function
    auto result = services::DiffService::diffDirectories(filesA, filesB, nameA, nameB);

    // Convert result to JavaScript object
    val jsResult = val::object();
    jsResult.set("success", result.success);
    jsResult.set("errorMessage", result.errorMessage);
    jsResult.set("data", jsonToVal(result.data));

    return jsResult;
}

// Emscripten bindings
EMSCRIPTEN_BINDINGS(diff_module) {
    function("diffFiles", &diffFiles);
    function("diffDirectories", &diffDirectories);
}
