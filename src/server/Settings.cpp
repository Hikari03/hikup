#include "Settings.hpp"

#include "utils.hpp"
#include "includes/toml.hpp"



Settings::Settings ( const Settings& other ) {

    if (this == &other)
        return;

    wantHttp = other.wantHttp;
    authUser = other.authUser;
    authPass = other.authPass;
    httpAddress = other.httpAddress;
    httpProtocol = other.httpProtocol;
    hostname = other.hostname;
    httpDisplayInBrowser = other.httpDisplayInBrowser;
    hikupPort = other.hikupPort;
    syncTargets = other.syncTargets;
    syncPeriod = other.syncPeriod;
}

Settings Settings::loadFromFile ( const std::filesystem::path& filePath ) {
    toml::parse_result settings;

    try { settings = toml::parse_file(filePath.string()); }
    catch ( const toml::parse_error& err ) {
        Utils::elog(
            "Error parsing file '" + *err.source().path + "':\n" + std::string(err.description()) + "\n (" + err.
            source().begin + ")\n"
        );
        throw std::runtime_error(
            "Could not load settings from " + filePath.string()
        );
    }

    if ( settings.empty() ) {
        throw std::runtime_error(
            "Could not load settings from " + filePath.string()
        );
    }

    Settings result;

    // node_view::value_or() falls back to the default when the key is missing
    // or holds a different type — the as_boolean()->value_or() chain
    // dereferenced a null pointer in exactly those cases.
    result.wantHttp = settings["server"]["wantHttpServer"].value_or(false);
    result.hostname = settings["server"]["hostname"].value_or(std::string("<NOT-DEFINED>"));
    result.hikupPort = settings["server"]["hikupPort"].value_or(6998);

    if ( result.wantHttp ) {
        result.httpAddress = settings["server"]["httpAddress"].value_or(std::string("http://0.0.0.0:6997"));
        result.httpProtocol = settings["server"]["httpProtocol"].value_or(std::string("http"));
        result.httpDisplayInBrowser = settings["server"]["httpDisplayInBrowser"].value_or(false);
    }

    result.authUser = settings["auth"]["user"].value_or(std::string("admin"));
    result.authPass = settings["auth"]["password"].value_or(std::string("admin"));

    if ( const auto syncTargets = settings["syncTargets"]["targets"].as_array() ) {
        for ( const auto& entry : *syncTargets ) {
            const auto target = entry.as_table();
            if ( !target ) // tables have no value_or — skip non-table entries
                continue;

            result.syncTargets.emplace_back(
                (*target)["name"].value_or(std::string("INVALID")),
                (*target)["address"].value_or(std::string("INVALID")),
                (*target)["user"].value_or(std::string("INVALID")),
                (*target)["pass"].value_or(std::string("INVALID")),
                (*target)["tlsCertVerify"].value_or(false)
            );
        }
    }
    result.syncPeriod = settings["syncTargets"]["syncPeriod"].value_or(30);


    return result;
}

std::string Settings::toString () const {

    return std::string("settings: \n")
            + "  wantHttpServer: " + ( wantHttp ? "true" : "false" ) + "\n"
            + "  hostname: " + hostname + "\n"
            + "  hikupPort: " + std::to_string(hikupPort) + "\n"
            + "  httpAddress: " + httpAddress + "\n"
            + "  httpProtocol: " + httpProtocol + "\n"
            + "auth: \n"
            + "  user: " + authUser + "\n"
            + "  password: " + authPass + "\n"
            + [this]() -> std::string { // SyncTargets
                if ( syncTargets.empty() ) {
                    return "";
                }

                std::string result = "syncTargets:\n";

                for ( const auto& [targetName, targetAddress, targetUser, targetPass, tlsCertVerify] : syncTargets ) {
                    result += "  " + targetName + ":\n";
                    result += "    address: " + targetAddress + '\n';
                    result += "    user: " + targetUser + '\n';
                    result += "    pass: " + targetPass + '\n';
                    result += "    tlsCertVerify: " + std::to_string(tlsCertVerify) + '\n';
                    result += '\n';
                }

                result += "  syncPeriod: " + std::to_string(syncPeriod) + '\n';
                return result;
            }();

}

std::ostream& operator << ( std::ostream& os, const Settings& settings ) {
    return os << settings.toString();
}
