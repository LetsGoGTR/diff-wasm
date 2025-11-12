#pragma once

#include <json/json.h>
#include <string>
#include <vector>

#include "ServiceResult.h"
#include "diff/DiffTreeWasm.h"

namespace services
{

    class DiffService
    {
      public:
        static ServiceResult diff(const std::string &contentA,
                                  const std::string &contentB,
                                  const std::string &nameA,
                                  const std::string &nameB);

        static ServiceResult diffDirectories(const std::vector<treediff::FileInfo> &filesA,
                                             const std::vector<treediff::FileInfo> &filesB,
                                             const std::string &nameA = "WorkspaceA",
                                             const std::string &nameB = "WorkspaceB");

      private:
        static const std::vector<std::string> supportedFormats_;

        // Check if a file format is supported
        static bool isSupportedFormat(const std::string &fileName);

        // Detect file type from extension
        static std::string detectFileType(const std::string &fileName);

        // Extract extension from filename
        static std::string getExtension(const std::string &fileName);

        // Type-specific diff handlers
        static ServiceResult diffYaml(const std::string &contentA,
                                      const std::string &contentB,
                                      const std::string &nameA,
                                      const std::string &nameB);
        static ServiceResult diffPython(const std::string &contentA,
                                        const std::string &contentB,
                                        const std::string &nameA,
                                        const std::string &nameB);
        static ServiceResult diffText(const std::string &contentA,
                                      const std::string &contentB,
                                      const std::string &nameA,
                                      const std::string &nameB);
    };

}  // namespace services
