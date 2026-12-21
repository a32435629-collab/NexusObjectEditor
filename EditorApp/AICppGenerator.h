#pragma once

#include <string>

namespace nexus::editor {

class AICppGenerator {
public:
    // Calls the OpenAI Chat Completions API. The API key is used only for this request.
    [[nodiscard]] static bool generate(const std::string& apiKey,
                                       const std::string& model,
                                       const std::string& prompt,
                                       std::string& generatedCode,
                                       std::string& error);
};

} // namespace nexus::editor
