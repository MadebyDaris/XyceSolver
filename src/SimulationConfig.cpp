#include "SimulationConfig.h"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <map>
#include <sstream>

namespace XyceSolver {

namespace {

std::string trim(const std::string& value) {
    std::size_t start = 0;
    while (start < value.size() && std::isspace(static_cast<unsigned char>(value[start]))) {
        ++start;
    }

    std::size_t end = value.size();
    while (end > start && std::isspace(static_cast<unsigned char>(value[end - 1]))) {
        --end;
    }

    return value.substr(start, end - start);
}

struct JsonValue {
    enum class Type {
        Null,
        Bool,
        Number,
        String,
        Array,
        Object
    };

    Type type = Type::Null;
    bool boolValue = false;
    double numberValue = 0.0;
    std::string stringValue;
    std::vector<JsonValue> arrayValue;
    std::map<std::string, JsonValue> objectValue;
};

class JsonParser {
public:
    explicit JsonParser(std::string text) : text_(std::move(text)) {}

    bool parse(JsonValue& value, std::string& error) {
        skipWhitespace();
        if (!parseValue(value, error)) {
            return false;
        }

        skipWhitespace();
        if (index_ != text_.size()) {
            error = "Unexpected trailing characters in JSON";
            return false;
        }

        return true;
    }

private:
    bool parseValue(JsonValue& value, std::string& error) {
        skipWhitespace();
        if (index_ >= text_.size()) {
            error = "Unexpected end of JSON";
            return false;
        }

        char c = text_[index_];
        if (c == '{') {
            return parseObject(value, error);
        }
        if (c == '[') {
            return parseArray(value, error);
        }
        if (c == '"') {
            value.type = JsonValue::Type::String;
            return parseString(value.stringValue, error);
        }
        if (c == 't' || c == 'f') {
            return parseBool(value, error);
        }
        if (c == 'n') {
            return parseNull(value, error);
        }
        if (c == '-' || std::isdigit(static_cast<unsigned char>(c))) {
            return parseNumber(value, error);
        }

        error = std::string("Unexpected JSON token: ") + c;
        return false;
    }

    bool parseObject(JsonValue& value, std::string& error) {
        if (!consume('{')) {
            error = "Expected '{'";
            return false;
        }

        value.type = JsonValue::Type::Object;
        value.objectValue.clear();

        skipWhitespace();
        if (peek('}')) {
            consume('}');
            return true;
        }

        while (index_ < text_.size()) {
            std::string key;
            if (!parseString(key, error)) {
                return false;
            }

            skipWhitespace();
            if (!consume(':')) {
                error = "Expected ':' after object key";
                return false;
            }

            JsonValue child;
            if (!parseValue(child, error)) {
                return false;
            }

            value.objectValue[key] = child;

            skipWhitespace();
            if (consume('}')) {
                return true;
            }
            if (!consume(',')) {
                error = "Expected ',' or '}' in object";
                return false;
            }
            skipWhitespace();
        }

        error = "Unterminated object";
        return false;
    }

    bool parseArray(JsonValue& value, std::string& error) {
        if (!consume('[')) {
            error = "Expected '['";
            return false;
        }

        value.type = JsonValue::Type::Array;
        value.arrayValue.clear();

        skipWhitespace();
        if (peek(']')) {
            consume(']');
            return true;
        }

        while (index_ < text_.size()) {
            JsonValue child;
            if (!parseValue(child, error)) {
                return false;
            }
            value.arrayValue.push_back(child);

            skipWhitespace();
            if (consume(']')) {
                return true;
            }
            if (!consume(',')) {
                error = "Expected ',' or ']' in array";
                return false;
            }
            skipWhitespace();
        }

        error = "Unterminated array";
        return false;
    }

    bool parseString(std::string& out, std::string& error) {
        if (!consume('"')) {
            error = "Expected string opening quote";
            return false;
        }

        std::ostringstream result;
        while (index_ < text_.size()) {
            char c = text_[index_++];
            if (c == '\\') {
                if (index_ >= text_.size()) {
                    error = "Invalid escape sequence in string";
                    return false;
                }
                char esc = text_[index_++];
                switch (esc) {
                case '"': result << '"'; break;
                case '\\': result << '\\'; break;
                case '/': result << '/'; break;
                case 'b': result << '\b'; break;
                case 'f': result << '\f'; break;
                case 'n': result << '\n'; break;
                case 'r': result << '\r'; break;
                case 't': result << '\t'; break;
                default:
                    error = "Unsupported escape sequence in string";
                    return false;
                }
                continue;
            }
            if (c == '"') {
                out = result.str();
                return true;
            }
            result << c;
        }

        error = "Unterminated string";
        return false;
    }

    bool parseBool(JsonValue& value, std::string& error) {
        if (text_.compare(index_, 4, "true") == 0) {
            index_ += 4;
            value.type = JsonValue::Type::Bool;
            value.boolValue = true;
            return true;
        }
        if (text_.compare(index_, 5, "false") == 0) {
            index_ += 5;
            value.type = JsonValue::Type::Bool;
            value.boolValue = false;
            return true;
        }

        error = "Invalid boolean token";
        return false;
    }

    bool parseNull(JsonValue& value, std::string& error) {
        if (text_.compare(index_, 4, "null") == 0) {
            index_ += 4;
            value.type = JsonValue::Type::Null;
            return true;
        }
        error = "Invalid null token";
        return false;
    }

    bool parseNumber(JsonValue& value, std::string& error) {
        std::size_t start = index_;
        if (text_[index_] == '-') {
            ++index_;
        }
        while (index_ < text_.size() && std::isdigit(static_cast<unsigned char>(text_[index_]))) {
            ++index_;
        }
        if (index_ < text_.size() && text_[index_] == '.') {
            ++index_;
            while (index_ < text_.size() && std::isdigit(static_cast<unsigned char>(text_[index_]))) {
                ++index_;
            }
        }

        const std::string token = text_.substr(start, index_ - start);
        if (token.empty() || token == "-") {
            error = "Invalid numeric token";
            return false;
        }

        value.type = JsonValue::Type::Number;
        value.numberValue = std::stod(token);
        return true;
    }

    void skipWhitespace() {
        while (index_ < text_.size() && std::isspace(static_cast<unsigned char>(text_[index_]))) {
            ++index_;
        }
    }

    bool consume(char expected) {
        if (index_ < text_.size() && text_[index_] == expected) {
            ++index_;
            return true;
        }
        return false;
    }

    bool peek(char expected) const {
        return index_ < text_.size() && text_[index_] == expected;
    }

    std::string text_;
    std::size_t index_ = 0;
};

bool getObjectField(const JsonValue& objectValue, const std::string& key, JsonValue& out) {
    if (objectValue.type != JsonValue::Type::Object) {
        return false;
    }

    const auto it = objectValue.objectValue.find(key);
    if (it == objectValue.objectValue.end()) {
        return false;
    }

    out = it->second;
    return true;
}

std::string getStringOrDefault(const JsonValue& objectValue, const std::string& key, const std::string& defaultValue) {
    JsonValue field;
    if (!getObjectField(objectValue, key, field) || field.type != JsonValue::Type::String) {
        return defaultValue;
    }
    return trim(field.stringValue);
}

bool parseParametersObject(
    const JsonValue& objectValue,
    std::map<std::string, std::string>& parameters,
    std::string& errorMessage
) {
    if (objectValue.type != JsonValue::Type::Object) {
        errorMessage = "'parameters' must be a JSON object";
        return false;
    }

    for (const auto& kv : objectValue.objectValue) {
        if (kv.second.type == JsonValue::Type::String) {
            parameters[kv.first] = kv.second.stringValue;
        } else if (kv.second.type == JsonValue::Type::Number) {
            std::ostringstream ss;
            ss << kv.second.numberValue;
            parameters[kv.first] = ss.str();
        } else if (kv.second.type == JsonValue::Type::Bool) {
            parameters[kv.first] = kv.second.boolValue ? "true" : "false";
        } else {
            errorMessage = "Parameter value for '" + kv.first + "' must be string, number, or bool";
            return false;
        }
    }

    return true;
}

bool parseStringArray(
    const JsonValue& value,
    const std::string& fieldName,
    std::vector<std::string>& out,
    std::string& errorMessage
) {
    if (value.type != JsonValue::Type::Array) {
        errorMessage = "'" + fieldName + "' must be an array";
        return false;
    }

    out.clear();
    for (const auto& entry : value.arrayValue) {
        if (entry.type != JsonValue::Type::String) {
            errorMessage = "'" + fieldName + "' supports only string entries";
            return false;
        }
        const std::string path = trim(entry.stringValue);
        if (!path.empty()) {
            out.push_back(path);
        }
    }

    return true;
}

} // namespace

std::string toString(AnalysisType analysisType) {
    switch (analysisType) {
    case AnalysisType::Transient: return "transient";
    case AnalysisType::AC: return "ac";
    case AnalysisType::DC: return "dc";
    case AnalysisType::Auto:
    default:
        return "auto";
    }
}

AnalysisType parseAnalysisType(const std::string& value) {
    std::string lower = value;
    std::transform(lower.begin(), lower.end(), lower.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });

    if (lower == "transient" || lower == "tran") {
        return AnalysisType::Transient;
    }
    if (lower == "ac") {
        return AnalysisType::AC;
    }
    if (lower == "dc") {
        return AnalysisType::DC;
    }
    return AnalysisType::Auto;
}

bool loadBatchConfigFromJson(
    const std::string& configPath,
    BatchConfig& batchConfig,
    std::string& errorMessage
) {
    std::ifstream in(configPath);
    if (!in.is_open()) {
        errorMessage = "Failed to open batch config: " + configPath;
        return false;
    }

    std::ostringstream buffer;
    buffer << in.rdbuf();

    JsonValue root;
    JsonParser parser(buffer.str());
    if (!parser.parse(root, errorMessage)) {
        errorMessage = "Failed to parse batch config JSON: " + errorMessage;
        return false;
    }

    if (root.type != JsonValue::Type::Object) {
        errorMessage = "Batch config root must be a JSON object";
        return false;
    }

    batchConfig.outputDirectory = getStringOrDefault(root, "output_dir", "batch_results");

    JsonValue globalPluginsField;
    if (getObjectField(root, "plugin_paths", globalPluginsField)) {
        if (!parseStringArray(globalPluginsField, "plugin_paths", batchConfig.pluginLibraries, errorMessage)) {
            return false;
        }
    } else {
        batchConfig.pluginLibraries.clear();
    }

    JsonValue jobsField;
    if (!getObjectField(root, "jobs", jobsField) || jobsField.type != JsonValue::Type::Array) {
        errorMessage = "Batch config must include array field 'jobs'";
        return false;
    }

    batchConfig.jobs.clear();
    for (std::size_t i = 0; i < jobsField.arrayValue.size(); ++i) {
        const JsonValue& jobValue = jobsField.arrayValue[i];
        if (jobValue.type != JsonValue::Type::Object) {
            errorMessage = "Each item in 'jobs' must be an object";
            return false;
        }

        SimulationJobConfig job;
        job.name = getStringOrDefault(jobValue, "name", "job_" + std::to_string(i + 1));
        job.netlistPath = getStringOrDefault(jobValue, "netlist", "");
        job.outputPrefix = getStringOrDefault(jobValue, "output_prefix", job.name);
        job.analysisType = parseAnalysisType(getStringOrDefault(jobValue, "analysis", "auto"));
        job.pluginLibraries = batchConfig.pluginLibraries;

        if (job.netlistPath.empty()) {
            errorMessage = "Job '" + job.name + "' must define 'netlist'";
            return false;
        }

        JsonValue paramsField;
        if (getObjectField(jobValue, "parameters", paramsField)) {
            if (!parseParametersObject(paramsField, job.parameters, errorMessage)) {
                errorMessage = "Job '" + job.name + "': " + errorMessage;
                return false;
            }
        }

        JsonValue pluginsField;
        if (getObjectField(jobValue, "plugin_paths", pluginsField)) {
            if (!parseStringArray(pluginsField, "plugin_paths", job.pluginLibraries, errorMessage)) {
                errorMessage = "Job '" + job.name + "': " + errorMessage;
                return false;
            }
        }

        JsonValue sweepField;
        if (getObjectField(jobValue, "sweep", sweepField)) {
            if (sweepField.type != JsonValue::Type::Object) {
                errorMessage = "Job '" + job.name + "': 'sweep' must be an object";
                return false;
            }

            job.sweep.parameterName = getStringOrDefault(sweepField, "param", "");
            if (job.sweep.parameterName.empty()) {
                errorMessage = "Job '" + job.name + "': 'sweep.param' is required";
                return false;
            }

            JsonValue valuesField;
            if (!getObjectField(sweepField, "values", valuesField) || valuesField.type != JsonValue::Type::Array) {
                errorMessage = "Job '" + job.name + "': 'sweep.values' array is required";
                return false;
            }

            for (const auto& value : valuesField.arrayValue) {
                if (value.type == JsonValue::Type::String) {
                    job.sweep.values.push_back(value.stringValue);
                } else if (value.type == JsonValue::Type::Number) {
                    std::ostringstream ss;
                    ss << value.numberValue;
                    job.sweep.values.push_back(ss.str());
                } else {
                    errorMessage = "Job '" + job.name + "': 'sweep.values' supports only strings/numbers";
                    return false;
                }
            }

            if (job.sweep.values.empty()) {
                errorMessage = "Job '" + job.name + "': 'sweep.values' cannot be empty";
                return false;
            }

            job.hasSweep = true;
        }

        batchConfig.jobs.push_back(job);
    }

    if (batchConfig.jobs.empty()) {
        errorMessage = "Batch config has no jobs";
        return false;
    }

    return true;
}

std::vector<SimulationJobConfig> expandSweepJobs(const SimulationJobConfig& job) {
    if (!job.hasSweep) {
        return {job};
    }

    std::vector<SimulationJobConfig> expanded;
    expanded.reserve(job.sweep.values.size());

    for (const auto& value : job.sweep.values) {
        SimulationJobConfig instance = job;
        instance.hasSweep = false;
        instance.parameters[job.sweep.parameterName] = value;

        const std::string suffix = "_" + job.sweep.parameterName + "=" + value;
        instance.name += suffix;
        instance.outputPrefix += suffix;

        expanded.push_back(instance);
    }

    return expanded;
}

} // namespace XyceSolver
