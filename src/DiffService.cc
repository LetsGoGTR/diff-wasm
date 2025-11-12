#include "DiffService.h"

#include "diff/DiffPython.h"
#include "diff/DiffText.h"
#include "diff/DiffYaml.h"
#include "diff/DiffTreeWasm.h"

#include <algorithm>

const std::vector<std::string> services::DiffService::supportedFormats_ = {
        ".yaml", ".yml", ".srl", ".py", ".txt", ".log", ".cfg", ".conf", ".ini", ".md", ".json"};

// Extract extension from filename (without filesystem)
std::string services::DiffService::getExtension(const std::string &fileName)
{
    // Find last dot
    size_t dotPos = fileName.find_last_of('.');
    if (dotPos == std::string::npos || dotPos == fileName.length() - 1) {
        return "";
    }
    return fileName.substr(dotPos);
}

std::string services::DiffService::detectFileType(const std::string &fileName)
{
    std::string ext = getExtension(fileName);

    // Convert to lowercase for case-insensitive comparison
    std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);

    if (ext == ".yaml" || ext == ".yml") {
        return "yaml";
    } else if (ext == ".srl" || ext == ".py") {
        return "python";
    } else {
        // Default to text-based diff for other formats
        return "text";
    }
}

bool services::DiffService::isSupportedFormat(const std::string &fileName)
{
    std::string ext = getExtension(fileName);
    std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);

    return std::find(supportedFormats_.begin(), supportedFormats_.end(), ext) !=
           supportedFormats_.end();
}

services::ServiceResult services::DiffService::diffYaml(const std::string &contentA,
                                                     const std::string &contentB,
                                                     const std::string &nameA,
                                                     const std::string &nameB)
{
    services::ServiceResult result;
    try {
        // Debug: Check if we enter the function
        if (contentA.empty() || contentB.empty()) {
            result.success = false;
            result.errorMessage = "YAML content is empty";
            return result;
        }

        auto diffs     = diff_utils::DiffYaml::compareFiles(contentA, contentB);
        result.data    = diff_utils::DiffYaml::generateResult(diffs, "Yaml", nameA, nameB);
        result.success = true;
    } catch (const std::exception &e) {
        result.success      = false;
        result.errorMessage = "YAML diff error: " + std::string(e.what());
    } catch (...) {
        result.success = false;
        result.errorMessage = "YAML diff unknown error";
    }
    return result;
}

services::ServiceResult services::DiffService::diffPython(const std::string &contentA,
                                                       const std::string &contentB,
                                                       const std::string &nameA,
                                                       const std::string &nameB)
{
    services::ServiceResult result;
    try {
        result.data    = DiffPython::runFromText(contentA, contentB, nameA, nameB);
        result.success = true;
    } catch (const std::exception &e) {
        result.success      = false;
        result.errorMessage = "Python diff error: " + std::string(e.what());
    }
    return result;
}

services::ServiceResult services::DiffService::diffText(const std::string &contentA,
                                                     const std::string &contentB,
                                                     const std::string &nameA,
                                                     const std::string &nameB)
{
    services::ServiceResult result;
    try {
        auto diffs     = diff_utils::DiffText::compareFiles(contentA, contentB);
        result.data    = diff_utils::DiffText::generateResult(diffs, nameA, nameB);
        result.success = true;
    } catch (const std::exception &e) {
        result.success      = false;
        result.errorMessage = "Text diff error: " + std::string(e.what());
    }
    return result;
}

services::ServiceResult services::DiffService::diffDirectories(
    const std::vector<treediff::FileInfo> &filesA,
    const std::vector<treediff::FileInfo> &filesB,
    const std::string &nameA,
    const std::string &nameB)
{
    services::ServiceResult result;
    result.success = false;

    Json::Value j;
    try {
        j = treediff::Run(filesA, filesB, nameA, nameB);
        result.success = true;
        result.data    = std::move(j);
    } catch (const std::exception& e) {
        result.errorMessage = std::string("treediff failed: ") + e.what();
    }

    return result;
}

services::ServiceResult services::DiffService::diff(const std::string &contentA,
                                                 const std::string &contentB,
                                                 const std::string &nameA,
                                                 const std::string &nameB)
{
    services::ServiceResult result;
    result.success = false;

    // Validate content is not empty
    if (contentA.empty()) {
        result.errorMessage = "Content A is empty";
        return result;
    }

    if (contentB.empty()) {
        result.errorMessage = "Content B is empty";
        return result;
    }

    // Validate both files have same extension
    std::string extA = getExtension(nameA);
    std::string extB = getExtension(nameB);
    std::transform(extA.begin(), extA.end(), extA.begin(), ::tolower);
    std::transform(extB.begin(), extB.end(), extB.begin(), ::tolower);

    if (extA != extB) {
        result.errorMessage = "File extensions do not match: " + extA + " vs " + extB;
        // Continue anyway, but include warning in result
    }

    // Check if format is supported
    if (!isSupportedFormat(nameA)) {
        result.errorMessage = "Unsupported file format: " + extA;
        return result;
    }

    // Detect file type and route to appropriate handler
    std::string fileType = detectFileType(nameA);

    if (fileType == "yaml") {
        return diffYaml(contentA, contentB, nameA, nameB);
    } else if (fileType == "python") {
        return diffPython(contentA, contentB, nameA, nameB);
    } else if (fileType == "text") {
        return diffText(contentA, contentB, nameA, nameB);
    } else {
        result.errorMessage = "Unknown file type: " + fileType;
        return result;
    }
}
