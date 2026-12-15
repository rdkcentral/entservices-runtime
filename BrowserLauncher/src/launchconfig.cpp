/*
 * If not stated otherwise in this file or this component's LICENSE file the
 * following copyright and licenses apply:
 *
 * Copyright 2020 RDK Management
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 * http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */
#include "launchconfig.h"
#include <unistd.h>
#include <glib.h>
#include <sys/statfs.h>

#include <utility>
#include <iomanip>
#include <fstream>
#include <string>
#include <sstream>
#include <vector>
#include <filesystem>
#include <cstdlib>
#include <type_traits>

#include <nlohmann/json.hpp>

namespace fs = std::filesystem;

using json = nlohmann::json;

namespace
{
    // internal
    //
    // Helper for printing parsed options
    template <typename T>
    void printOption(const char* name, const T& value)
    {
        std::stringstream ss;

        if constexpr (std::is_same_v<T, bool>)
        {
            ss << std::boolalpha << value;
        }
        else if constexpr (std::is_same_v<T, std::string>)
        {
            ss << std::quoted(value);
        }
        else if constexpr (std::is_same_v<T, LoadFailurePolicy>)
        {
            switch(value)
            {
                case LoadFailurePolicy::Ignore:
                    ss << std::quoted("ignore");
                    break;
                case LoadFailurePolicy::Display:
                    ss << std::quoted("display");
                    break;
                case LoadFailurePolicy::Terminate:
                default:
                    ss << std::quoted("terminate");
                    break;
            }
        }
        else if constexpr (std::is_same_v<T, LocalFilePath>)
        {
            ss << std::quoted(value.string());
        }
        else if constexpr (std::is_same_v<T, std::vector<LocalFilePath>>)
        {
            bool first = true;
            ss << '[';
            for (const auto& v : value)
            {
                if (first)
                    first = false;
                else
                    ss << ',';
                ss << v;
            }
            ss << ']';
        }
        else if constexpr (std::is_same_v<T, std::map<std::string, std::string>>)
        {
            bool first = true;
            ss << "{";
            for (const auto& [k, v] : value)
            {
                if (first)
                    first = false;
                else
                    ss << ',';
                ss << std::quoted(k) << ':' << std::quoted(v);
            }
            ss << "}";
        }
        else
        {
            ss << value;
        }

        g_message("%s = %s", name, ss.str().c_str());
    }

    // internal
    //
    // A helper utility, converts a string value to the type of launch option.
    // It is probably full of subtle bugs, use with caution.
    template <typename T>
    T processOption(const std::string& val, bool strict = true, bool invert = false)
    {
        auto _compare = strict ? strcmp : g_ascii_strcasecmp;
        if constexpr (std::is_same_v<T, bool>)
        {
            return (val.empty() || (_compare(val.c_str(), "false") == 0) || (val == "0")) == invert;
        }
        else if constexpr (std::is_same_v<T, LocalFilePath>)
        {
            fs::path fullPath = ([&val](){
                return val.starts_with( DEFAULT_LOCAL_FILE_DIR )
                    ? fs::path { val }
                    : fs::path { DEFAULT_LOCAL_FILE_DIR } /  val;
            })();
            std::error_code ec;
            if (fs::exists(fullPath, ec))
                return LocalFilePath(fullPath);
            g_warning("Specified path('%s') doesn't exist in local package dir('%s').", val.c_str(), DEFAULT_LOCAL_FILE_DIR);
            return {};
        }
        else if constexpr (std::is_same_v<T, std::vector<LocalFilePath>>)
        {
            std::vector<LocalFilePath> result;
            std::string token;
            std::stringstream ss { val };
            while (std::getline(ss, token, ';'))
            {
                auto fullPath = processOption<LocalFilePath>(token, strict);
                if (!fullPath.empty())
                    result.emplace_back(std::move(fullPath));
            }
            return result;
        }
        else if constexpr (std::is_same_v<T, LoadFailurePolicy>)
        {
            auto result = LoadFailurePolicy::Terminate;
            if (_compare(val.c_str(), "terminate") == 0)
                result = LoadFailurePolicy::Terminate;
            else if (_compare(val.c_str(), "display") == 0)
                result = LoadFailurePolicy::Display;
            else if (_compare(val.c_str(), "ignore") == 0)
                result = LoadFailurePolicy::Ignore;
            return result;
        }
        else if constexpr (std::is_same_v<T, int>)
        {
            return static_cast<int>(std::strtol(val.c_str(), nullptr, 10));
        }
        else if constexpr (std::is_same_v<T, std::string>)
        {
            return val;
        }
        else
        {
            g_warning("Unhandled type %s.", typeid(T).name());
            return val;
        }
    }

    unsigned calculateHomeDirCapacityInBytes()
    {
        constexpr unsigned defaultValue = 1 * 1024 * 1024;
        const gchar* homeDir = g_get_home_dir();
        struct statfs homePrivateFSStats{};
        if (statfs(homeDir, &homePrivateFSStats) < 0)
        {
            g_warning("failed to get get FS stats for %s, errno = %d", homeDir, errno);
            return defaultValue;
        }
        const unsigned homePrivateSizeBytes = homePrivateFSStats.f_bsize * homePrivateFSStats.f_blocks;
        g_info("%s size is %d bytes", homeDir, homePrivateSizeBytes);
        return homePrivateSizeBytes;
    }

    enum key_match_e {
        MATCH_POSITIVE  = 0,
        MATCH_NEGATIVE  = 1,
        MATCH_NONE      = 2
    };

    key_match_e matchKey(const std::string &key, const std::string &var, bool strict, bool keyFlag = true)
    {
        auto ret = MATCH_NONE;
        if (strict)
        {
            return ( key == var ) ? MATCH_POSITIVE : MATCH_NONE;
        }
        else if (g_ascii_strcasecmp(key.c_str(), var.c_str()) == 0)
        {
            ret = MATCH_POSITIVE;
        }
        else if (g_ascii_strncasecmp(key.c_str(), "enable", 6) == 0)
        {
            if (keyFlag)
            {
                ret = matchKey(key.substr(6), var, strict, false);
            }
        }
        else if (g_ascii_strncasecmp(key.c_str(), "disable", 7) == 0)
        {
            if (keyFlag)
            {
                ret = matchKey(key.substr(7), var, strict, false);
                if (ret == MATCH_POSITIVE)
                {
                    ret = MATCH_NEGATIVE;
                }
                else if (ret == MATCH_NEGATIVE)
                {
                    ret = MATCH_POSITIVE;
                }
            }
        }
        else if (g_ascii_strncasecmp(var.c_str(), "enable", 6) == 0)
        {
            if (g_ascii_strcasecmp(key.c_str(), var.c_str()+6) == 0)
            {
                ret = MATCH_POSITIVE;
            }
        }
        else if (g_ascii_strncasecmp(var.c_str(), "disable", 7) == 0)
        {
            if (g_ascii_strcasecmp(key.c_str(), var.c_str()+7) == 0)
            {
                ret = MATCH_NEGATIVE;
            }
        }
        return ret;
    }
}  // namespace

LaunchConfig::LaunchConfig(const std::string &configPath)
{
    // First parse given config file and apply options from configuration.options and configuration.envs
    do
    {
        if (configPath.empty())
        {
            g_info("Empty config path, proceeding with default configuration");
            break;
        }

        std::ifstream ifs(configPath);
        if (!ifs.is_open())
        {
            g_warning("Couldn't open config file at %s", configPath.c_str());
            break;
        }
        auto config = json::parse(ifs, nullptr, true, true);
        auto configuration = config.at("configuration");
        if (configuration.contains("options"))
        {
            auto options = configuration["options"];
            for (auto& [_, opt] : options.items())
            {
                const auto& key = opt["key"].get<std::string>();
                const auto& val = opt["value"].get<std::string>();

#define HANDLE_RDK_CONFIG_OPTION(type_, name_, init_, help_)        \
                if (key == #name_)                                  \
                {                                                   \
                    m_##name_ = processOption<type_>(val);          \
                }                                                   \
                else

                FOR_EACH_RDK_CONFIG_OPTION(HANDLE_RDK_CONFIG_OPTION)
                {
                    g_message("Unknown option: %s", key.c_str());
                }
            }
        }

        if (configuration.contains("envs"))
        {
            auto envs = configuration["envs"];
            for (auto& [_, opt] : envs.items())
            {
                const auto& key = opt["key"].get<std::string>();
                const auto& val = opt["value"].get<std::string>();
                m_browserEnvs[key] = val;
            }
        }
    } while (0);

    // Next deduce "other" options and perform a sanity check
    m_totalDiskSpaceBytes = calculateHomeDirCapacityInBytes();

    if (m_localStorageQuotaBytes < 0)
        m_localStorageQuotaBytes = estimateLocalStorageQuota();

    if (m_indexedDBStorageQuotaRatio < 0 || m_indexedDBStorageQuotaRatio > 100)
        m_indexedDBStorageQuotaRatio = 50;

    if (const auto* endpoint = g_getenv("FIREBOLT_ENDPOINT"); endpoint != nullptr)
        m_fireboltEndpoint = endpoint;

    if (const char* env = g_getenv("LANG"); env != nullptr)
    {
        std::string lang { env };

        // strip off codeset
        lang = lang.substr(0, lang.find('.'));

        // replace posix style '_' with '-', ie. "en_GB" becomes "en-GB"
        if ((lang.length() > 2) && (lang[2] == '_'))
        {
            lang[2] = '-';
        }
        // apparently if country code is present and is only 2 digits long,
        // then it must be upper case, ie. "en-GB" not "en-gb"
        if ((lang.length() == 5) && (lang[2] == '-'))
        {
            lang[3] = std::toupper(lang[3]);
            lang[4] = std::toupper(lang[4]);
        }
        m_navigatorLanguage = lang;

        if (lang[2] == '-')
            m_locale = lang.substr(3);
    }
    else
    {
        m_navigatorLanguage = "en";
    }

    m_runtimeDir = ([](){
        std::string result = DEFAULT_RUNTIME_DIR;
        char exe_path[PATH_MAX];
        ssize_t len = readlink("/proc/self/exe", exe_path, sizeof(exe_path) - 1);
        if (len != -1) {
            exe_path[len] = '\0';
            gchar *tmp = g_path_get_dirname(exe_path);
            result = std::string(tmp);
            g_free(tmp);
        }
        return result;
    })();
}

int LaunchConfig::estimateLocalStorageQuota() const
{
    // if no custom local storage quota is specified we use predefined values
    // which are optimal for average (leaning towards optimistic) cases

    // CAUTION!
    // below defaults assume only 1 local storage file is used, so if
    // both the app and index.html are going to use local storage, the custom
    // value should be defined for such application - please note that in such
    // case the quota will apply to each file separately

    // the overall formula for obtaining LS quota is:
    // (
    // total disk space of /home/private/
    // - disk space reserved for WPE WebKit (cookie jar etc.) (150K[average]-300K[worst])
    // - SQLite shared memory file (one per DB) (32K)
    // )
    // / 2.0 (one half of the space is for DB file, and the other is for WAL file)
    // / LS-to-DB-file-ratio (2.5[average]-4.5[worst])

    const int homePrivateSizeBytes = totalDiskSpaceBytes();
    if (homePrivateSizeBytes <= 1 * 1024 * 1024)
        return 150 * 1024;
    if (homePrivateSizeBytes <= 2 * 1024 * 1024)
        return 350 * 1024;
    if (homePrivateSizeBytes <= 3 * 1024 * 1024)
        return 570 * 1024;
    return 770 * 1024;
}

void LaunchConfig::printConfig() const
{
#define PRINT_OPTION(type_, name_, init_, help_)    \
    printOption(#name_, name_());

    FOR_EACH_RDK_CONFIG_OPTION(PRINT_OPTION)
    FOR_EACH_ENV_OPTION(PRINT_OPTION)

#undef PRINT_OPTION
}

void LaunchConfig::applyCmdLineOptions(std::map<std::string, std::string> options)
{
    for (const auto& [key, val] : options)
        applyOption(key, val);
    normalizeQuotas();
}

void LaunchConfig::applyOption(const std::string& key, const std::string& val, bool strict)
{
    key_match_e match = MATCH_NONE;
#define HANDLE_RDK_CONFIG_OPTION(type_, name_, init_, help_)                    \
    if ((match = matchKey(key, #name_, strict)) != MATCH_NONE)                  \
    {                                                                           \
        m_##name_ = processOption<type_>(val, strict, match == MATCH_NEGATIVE); \
    }                                                                           \
    else

    FOR_EACH_RDK_CONFIG_OPTION(HANDLE_RDK_CONFIG_OPTION)
    {
        g_message("Unknown option: %s", key.c_str());
    }
#undef HANDLE_RDK_CONFIG_OPTION
}

std::string stringify(const json &j)
{
    if (j.is_string())
    {
        return j.get<std::string>();
    }
    else if (j.is_number() && j == 0)
    {
        return "0";
    }
    else
    {
        return j.dump();
    }
}

// The override blobs the container environment carries, as defined by
// urn:rdk:config:overrides in the OCI package spec. Each holds a flat map of
// option name to value, naming the options declared in launchconfigoptions.h.
void LaunchConfig::applyConfigOverrides(const char* source, const std::string& overrides)
{
    auto config = json::parse(overrides, nullptr, true, true);
    if (!config.is_object())
    {
        g_warning("%s is not an object, ignoring", source);
        return;
    }

    g_message("Applying overrides from %s", source);

    if (config.contains("options"))
    {
        auto options = config["options"];
        for (auto& [key, val] : options.items())
        {
            if (!val.is_string())
            {
                if (!val.is_primitive() || val.is_null())
                {
                    g_warning("Option %s in %s is not a value, ignoring", key.c_str(), source);
                    continue;
                }
                g_message("Option %s in %s is not a string, converting", key.c_str(), source);
            }

            applyOption(key, stringify(val), false);
        }
    }
    else
    {
        g_message("No options in %s", source);
    }

    if (config.contains("envs"))
    {
        auto envs = config["envs"];
        for (auto& [key, val] : envs.items())
        {
            if (!val.is_string())
            {
                g_warning("Env %s in %s is not a string, ignoring", key.c_str(), source);
                continue;
            }

            m_browserEnvs[key] = stringify(val);
        }
    }
    else
    {
        g_message("No envs in %s", source);
    }

    normalizeQuotas();
}

// The quota options carry sentinels the constructor resolves once the config
// file has been read: a negative local storage quota means "estimate from the
// data storage capacity", and a ratio outside 0-100 is not a ratio. Anything
// applied after the constructor has to resolve them again, or the value reaches
// WebKit unchecked and a documented -1 turns into a quota of 4294967295 bytes.
void LaunchConfig::normalizeQuotas()
{
    if (m_localStorageQuotaBytes < 0)
        m_localStorageQuotaBytes = estimateLocalStorageQuota();

    if (m_indexedDBStorageQuotaRatio < 0 || m_indexedDBStorageQuotaRatio > 100)
        m_indexedDBStorageQuotaRatio = 50;
}
