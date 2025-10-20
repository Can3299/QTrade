#include <iostream>
#include <thread>
#include <fstream>
#include <chrono>
#include <vector>
#include <map>

#include "communication/C_Telegram.hpp"
#include "analysis/strategies/strategies.hpp"
#include "analysis/indicators/indicators.hpp"
#include "ASCIIColors.hpp"

using namespace std;


string GlobalLogFile = "./data/QTrade.log";
namespace comm {
    string GlobalAPIUrlWithToken = "https://api.telegram.org/bot";
}


// void mainProgress(telegramBot& bot, size_t waitTime) {
//     while (bot.generalStatus) {

//     }
    
// }


void getMessages(vector<comm::result>& results, int64_t& lastUpdateId, const float tickRate, bool runLoop = true) {
    int delayTime = 1 / tickRate;
    int resultsBeforeSize = results.size();


    while (runLoop) {
        results = comm::getUpdates(lastUpdateId);


        this_thread::sleep_for(chrono::milliseconds(delayTime));
    }
    
}


int main(int argc, char* argv[]) {
    writeLogFile({"INFO", "main", "Program started"});
    vector<comm::result> results;
    int64_t lastUpdateId = 0;
    int resultsBeforeSize = results.size();


    // Check arguments
    // -h / --help      // Provides information about the operation of the program
    // -u / --url       // Specifies the URL to which the request will be sent
    // -t / --token     // Specifies the token so that request can be sent
    // --tokenFile      // Specifies the path to the token file to be securely accessed
    for (size_t i = 0; i < argc; i++) {
        string arg = argv[i];

        if (arg == "-h" || arg == "--help") {
            cout << "QTrade comm::telegram Test Program" << endl;
            cout << "// -h / --help      // Provides information about the operation of the program" << endl;
            cout << "// -t / --token     // Specifies the token so that request can be sent" << endl;
            cout << "// --tokenFile      // Specifies the path to the token file to be securely accessed" << endl;


            return 0;
        } else if (arg == "-t" || arg == "--token") {
            comm::GlobalAPIUrlWithToken += argv[i + 1];

        } else if (arg == "--tokenFile") {
            ifstream secretFile(argv[i + 1]);
            if (!secretFile.is_open()) {
                cerr << "The file specified by \"--tokenFile\" could not be opened." << endl;
                return 1;
            }

            {
                string token;
                getline(secretFile, token);
                comm::GlobalAPIUrlWithToken += token;
            }

        }
    }


    // QTrade Telegram Shell
    cout << "Welcome to \"QTrade Example Telegram Bot\"!" << endl;
    cout << "No parameters are set by default, so please set the suitable parameters." << endl;
    cout << "Use the \"help\" command to get help." << endl;
    cout << endl;

    struct telegramBot {
        enum permission {Nobody, Admin, Everyone};
        struct botSettings {
            string token;
            string apiUrl;
            string strategyName;
            string indicatorName;
            permission telegramCommends = Nobody;
            permission singleUseMode = Nobody;
        };
        struct adminSystem {
            bool useBotAdmin = false;
            vector<comm::result::message::fromST> admins;
        };

        bool generalStatus = false;
        time_t generalStartTime;
        botSettings settings;
        adminSystem admin;

        // Services
        bool getMessages = false;
        time_t getMessagesStartTime;
        bool checkMessages = false;
        time_t checkMessagesStartTime;
        // Analysis
        bool analyzeStrategy = false;
        time_t analyzeStrategyStartTime;
        bool analyzeIndicator = false;
        time_t analyzeIndicatorStartTime;
    };


    telegramBot bot;

    map<string, string> commandHelp = {
        {
            "help", 
            "QTrade Telegram Shell\n"
            "These shell commands are defined internally.  Type \"help\" to see this list.\n"
            "Type \"help name\" to find out more about the function \"name\".\n"
        },
        {
            "helpCommands",
            "All commands:\n"
            " list           Used to obtain information about Indicators and Strategies.\n"
            " bot            Used for the status of the bot.\n"
            " bot-settings   Used to configure the bot's settings.\n"
            " bot-admin      Used to configure Admin System\n"
            " clear          Used to clean the terminal screen.\n"
            " exit           Used to exit the QTrade Telegram Shell.\n"
        },
        {
            "list",
            "Usage: list <OPTION>\n"
            "Provides information about the <OPTION>.\n"
            "\n"
            "All OPTIONS:\n"
            " -s, --strategy     Used to provide information about all Strategies.\n"
            " -i, --indicator    Used to provide information about all Indicators.\n"
        },
        {
            "bot",
            "Usage: bot <OPTION>\n"
            "Change the bot 's general status.\n"
            "\n"
            "Status OPTIONS\n"
            " --start=<SERVICENAME>    Starts the Bot (Required settings must be configured).\n"
            " --stop=<SERVICENAME>     Stops the Bot.\n"
            " --forceStop              Forces the Bot to stop (May cause problems).\n"
            " -s , --status=<INFO>     Shows the current status of the Bot ().\n"
        },
        {
            "bot-settings",
            "Usage: bot-settings <OPTION>\n"
            "Change the bot 's general settings.\n"
            "\n"
            "Settings OPTIONS\n"
            " -l, --list                        List all settings.\n"
            " -t, --token                       Set the Bot Token.\n"
            " --url=<APIURL>                    Set the Full API URL (Without Token).\n"
            " -s, --strategy=<STRATEGYNAME>     Set the Strategy.\n"
            " -i, --indicator=<INDICATORNAME>   Set the Indicator.\n"
            " --telegramCommends=<Nobody, Admin, Everyone>  Used to determine who can use the bot on Telegram.\n"
            " --singleUseMode=<Nobody, Admin, Everyone>  Used for temporary use of the bot via Telegram (settings are not saved).\n"
        },
        {
            "bot-admin",
            "Usage: bot-admin <OPTION>\n"
            "Change the bot 's Admin System settings.\n"
            "\n"
            "Admin OPTIONS\n"
            " -l, --list               List all Admins.\n"
            " -e, --enable             Set the enable Admin System.\n"
            " -d, --disable            Set the disable Admin System.\n"
            " -n, --new                Add new Admin\n"
            " -r, --remove=<ADMINID>   Remove Admin\n"
        },
        {
            "clear",
            ""
        },
        {
            "exit",
            ""
        }
    };

    bot.settings.apiUrl = comm::GlobalAPIUrlWithToken;


    while (true) {
        string shell;
        vector<string> shellCommand;

        cout << endl;
        cout << coloredText("QTrade/TelegramBot/Shell", 94, 0, 0) << "  " << ((bot.generalStatus) ? coloredText("active (running)", 32, 0, 2) : coloredText("inactive (dead)", 0, 0, 2)) << endl;
        cout <<  coloredText("❯ ", 36, 0, 0);
        getline(cin, shell);

        cout << useColor(90, 0, 0);

        // Parse the command
        while (true) {
            size_t spaceIndex = shell.find(" ");
            if (spaceIndex == string::npos) {
                if (!shell.empty()) {
                    shellCommand.push_back(shell);
                }
                break;
            }

            string token = shell.substr(0, spaceIndex);
            shell.erase(0, spaceIndex + 1);
            if (!token.empty()) {
                shellCommand.push_back(token);
            }

        }


        // Commands
        if (shellCommand.empty()) {
            continue;
        }

        if (shellCommand.at(0) == "help") {
            cout << commandHelp.at("help");
            cout << endl;

            if (shellCommand.size() >= 2) {
                // Parameters
                if (shellCommand.at(1) == "list") {
                    cout << commandHelp.at("list");

                } else if (shellCommand.at(1) == "bot") {
                    cout << commandHelp.at("bot");

                } else if (shellCommand.at(1) == "bot-settings") {
                    cout << commandHelp.at("bot-settings");

                } else if (shellCommand.at(1) == "bot-admin") {
                    cout << commandHelp.at("bot-admin");

                } else if (shellCommand.at(1) == "clear") {
                    cout << commandHelp.at("clear");

                } else if (shellCommand.at(1) == "exit") {
                    cout << commandHelp.at("exit");

                } else {
                    cout << commandHelp.at("helpCommands");

                }
            } else {
                cout << commandHelp.at("helpCommands");
            }
        } else if (shellCommand.at(0) == "list") {
            // Parameters
            if (shellCommand.size() >= 2) {
                if (shellCommand.at(1) == "-s" || shellCommand.at(1) == "--strategy") {
                    cout << coloredText("<VERSION>", 36, 0, 0) << " " << coloredText("<DEVELOPER>", 33, 0, 0) << "  " << coloredText("<LASTUPDATETIME>", 34, 0, 0) << " " << coloredText("<NAME>", 32, 0, 0) << endl;
                    
                    for (const auto& c : getStrategyInfo()) {
                        cout << coloredText(c.version, 36, 0, 0) << " " << coloredText(c.developer, 33, 0, 0) << "  " << coloredText(c.lastUpdateTime, 34, 0, 0) << " " << coloredText(c.name, 32, 0, 0) << endl;
                    }

                } else if (shellCommand.at(1) == "-i" || shellCommand.at(1) == "--indicator") {
                    cout << coloredText("<VERSION>", 36, 0, 0) << " " << coloredText("<DEVELOPER>", 33, 0, 0) << "  " << coloredText("<LASTUPDATETIME>", 34, 0, 0) << " " << coloredText("<NAME>", 32, 0, 0) << endl;

                    for (const auto& c : getIndicatorInfo()) {
                        cout << coloredText(c.version, 36, 0, 0) << " " << coloredText(c.developer, 33, 0, 0) << "  " << coloredText(c.lastUpdateTime, 34, 0, 0) << " " << coloredText(c.name, 32, 0, 0) << endl;
                    }

                } else {
                    cout << commandHelp.at("list");

                }
            } else {
                cout << commandHelp.at("list");

            }

        } else if (shellCommand.at(0) == "bot") {
            // Parameters
            if (shellCommand.size() >= 2) {
                if (shellCommand.at(1) == "--start") {
                    if (shellCommand.size() >= 3) {
                        if (shellCommand.at(2) == "getMessages") {
                            bot.getMessages = true;
                            bot.getMessagesStartTime = chrono::system_clock::to_time_t(std::chrono::system_clock::now());
                            cout << "Started: getMessages service." << endl;

                        } else if (shellCommand.at(2) == "checkMessages") {
                            bot.checkMessages = true;
                            bot.checkMessagesStartTime = chrono::system_clock::to_time_t(std::chrono::system_clock::now());
                            cout << "Started: checkMessages service." << endl;

                        } else if (shellCommand.at(2) == "analyzeStrategy") {
                            bot.analyzeStrategy = true;
                            bot.analyzeStrategyStartTime = chrono::system_clock::to_time_t(std::chrono::system_clock::now());
                            cout << "Started: analyzeStrategy service." << endl;

                        } else if (shellCommand.at(2) == "analyzeIndicator") {
                            bot.analyzeIndicator = true;
                            bot.analyzeIndicatorStartTime = chrono::system_clock::to_time_t(std::chrono::system_clock::now());
                            cout << "Started: analyzeIndicator service." << endl;

                        } else {
                            cout << "The selected Services could NOT be started. Please select the Services that are compatible with \"bot -s\"." << endl;
                        }
                    } else {
                        bot.getMessages = true;
                        bot.getMessagesStartTime = chrono::system_clock::to_time_t(std::chrono::system_clock::now());
                        cout << "Started: getMessages service." << endl;
                        bot.checkMessages = true;
                        bot.checkMessagesStartTime = chrono::system_clock::to_time_t(std::chrono::system_clock::now());
                        cout << "Started: checkMessages service." << endl;

                        bot.analyzeStrategy = true;
                        bot.analyzeStrategyStartTime = chrono::system_clock::to_time_t(std::chrono::system_clock::now());
                        cout << "Started: analyzeStrategy service." << endl;

                        bot.analyzeIndicator = true;
                        bot.analyzeIndicatorStartTime = chrono::system_clock::to_time_t(std::chrono::system_clock::now());
                        cout << "Started: analyzeIndicator service." << endl;
                    }

                    bot.generalStatus = true;
                    bot.generalStartTime = chrono::system_clock::to_time_t(std::chrono::system_clock::now());
                    cout << "Enabled: generalStatus." << endl;

                } else if (shellCommand.at(1) == "--stop") {
                    bot.generalStatus = false;

                } else if (shellCommand.at(1) == "--forceStop") {
                    
                } else if (shellCommand.at(1) == "-s" || shellCommand.at(1) == "--status") {
                    cout << ((bot.generalStatus) ? coloredText("●", 92, 0, 0) : coloredText("●", 91, 0, 0)) << " " << "qtrade.bot.service - QTrade by " << endl;
                    if (bot.generalStatus) {
                        cout << "\tActive: " << coloredText("active (running)", 92, 0, 0) << "  " << put_time(localtime(&bot.generalStartTime), "%Y-%m-%d %H:%M:%S") << endl;
                    } else {
                        cout << "\tActive: " << coloredText("inactive (dead)", 91, 0 ,0 ) << endl;
                    }

                    cout << endl;
                    cout << "Services" << endl;
                    cout << "--------------------------" << endl;
                    cout << "getMessages: ";
                    if (bot.getMessages) {
                        cout << coloredText("active", 92, 0, 0) << "  " << put_time(localtime(&bot.getMessagesStartTime), "%Y-%m-%d %H:%M:%S") << endl;
                    } else {
                        cout << coloredText("inactive", 91, 0 ,0 ) << endl;
                    }
                    cout << "checkMessages: ";
                    if (bot.checkMessages) {
                        cout << coloredText("active", 92, 0, 0) << "  " << put_time(localtime(&bot.checkMessagesStartTime), "%Y-%m-%d %H:%M:%S") << endl;
                    } else {
                        cout << coloredText("inactive", 91, 0 ,0 ) << endl;
                    }
                    cout << "analyzeStrategy: ";
                    if (bot.analyzeStrategy) {
                        cout << coloredText("active", 92, 0, 0) << "  " << put_time(localtime(&bot.analyzeStrategyStartTime), "%Y-%m-%d %H:%M:%S") << endl;
                    } else {
                        cout << coloredText("inactive", 91, 0 ,0 ) << endl;
                    }
                    cout << "analyzeIndicator: ";
                    if (bot.analyzeIndicator) {
                        cout << coloredText("active", 92, 0, 0) << "  " << put_time(localtime(&bot.analyzeIndicatorStartTime), "%Y-%m-%d %H:%M:%S") << endl;
                    } else {
                        cout << coloredText("inactive", 91, 0 ,0 ) << endl;
                    }
                } else {
                    cout << commandHelp.at("bot");

                }
            } else {
                cout << commandHelp.at("bot");
            
            }

        } else if (shellCommand.at(0) == "bot-settings") {
            // Parameters
            if (shellCommand.size() >= 2) {
                if (shellCommand.at(1) == "-l" || shellCommand.at(1) == "--list") {
                    cout << "Bot Settings" << endl;
                    cout << "==========================" << endl;
                    cout << "token: "; for (size_t i = 0; i < bot.settings.token.size(); i++) {cout << "*";} cout << endl;
                    cout << "apiUrl: " << bot.settings.apiUrl << endl;
                    cout << "strategyName: " << bot.settings.strategyName << endl;
                    cout << "indicatorName: " << bot.settings.indicatorName << endl;
                    cout << "telegramCommends: ";
                    switch (bot.settings.telegramCommends) {
                        case telegramBot::Nobody: cout << "Nobody"; break;
                        case telegramBot::Admin: cout << "Admin"; break;
                        case telegramBot::Everyone: cout << "Everyone"; break;
                    }
                    cout << endl;
                    cout << "singleUseMode: ";
                    switch (bot.settings.telegramCommends) {
                        case telegramBot::Nobody: cout << "Nobody"; break;
                        case telegramBot::Admin: cout << "Admin"; break;
                        case telegramBot::Everyone: cout << "Everyone"; break;
                    }
                    cout << endl;

                } else if ((shellCommand.at(1) == "-t" || shellCommand.at(1) == "--token")) {
                    cout << "Please enter the Bot Token:" << endl;
                    cout << "> ";
                    getline(cin, bot.settings.token);
                    cout << endl;

                    if (bot.settings.token.empty()) {
                        bot.settings.token.clear();
                        cout << "Token cleared." << endl;

                    } else {
                        if (!bot.settings.apiUrl.empty()) {
                            comm::GlobalAPIUrlWithToken = bot.settings.apiUrl + bot.settings.token;
                        }
                        cout << "The Token has been successfully configured." << endl;

                    }
                } else if (shellCommand.at(1) == "--url" && shellCommand.size() >= 2) {
                    if (shellCommand.size() >= 3) {
                        bot.settings.apiUrl = shellCommand.at(2);

                        if (!bot.settings.token.empty()) {
                            comm::GlobalAPIUrlWithToken = bot.settings.apiUrl + bot.settings.token;
                        }

                        cout << "The Url has been successfully configured." << endl;

                    } else {
                        bot.settings.apiUrl.clear();
                        cout << "Url cleared." << endl;

                    }
                } else if ((shellCommand.at(1) == "-s" || shellCommand.at(1) == "--strategy") && shellCommand.size() >= 3) {
                    for (const auto& c : getStrategyInfo()) {
                        if (c.name == shellCommand.at(2)) {
                            bot.settings.strategyName = c.name;
                            break;
                        }
                    }


                    if (!bot.settings.strategyName.empty()) {
                        cout << "The Strategy has been successfully configured, settings can be displayed using the \"bot-settings -l\" command." << endl;
                    } else {
                        cout << "The Strategy could NOT be configured. Please select the strategies that are compatible with \"list -s\"." << endl;
                    }
                } else if ((shellCommand.at(1) == "-i" || shellCommand.at(1) == "--indicator") && shellCommand.size() >= 3) {
                    for (const auto& c : getIndicatorInfo()) {
                        if (c.name == shellCommand.at(2)) {
                            bot.settings.indicatorName = c.name;
                            break;
                        }

                    }


                    if (!bot.settings.indicatorName.empty()) {
                        cout << "The Indicator has been successfully configured, settings can be displayed using the \"bot-settings -l\" command." << endl;

                    } else {
                        cout << "The Indicator could NOT be configured. Please select the strategies that are compatible with \"list -s\"." << endl;
                    }
                } else if (shellCommand.at(1) == "--telegramCommends" && shellCommand.size() >= 3) {
                    bool changed = false;

                    if (shellCommand.at(3) == "Nobody") {
                        bot.settings.telegramCommends = telegramBot::Nobody;
                        changed = true;

                    } else if (shellCommand.at(3) == "Admin") {
                        if (bot.admin.useBotAdmin) {
                            bot.settings.telegramCommends = telegramBot::Admin;
                            changed = true;

                            if (bot.admin.admins.empty()) {
                                cout << "Note: No admin has been set up." << endl;
                            }
                        } else {
                            cout << "The \"Admin System\" setting is not enabled, please refer to the help page using the \"help bot-admin\" command." << endl;

                        }

                    } else if (shellCommand.at(3) == "Everyone") {
                        bot.settings.telegramCommends = telegramBot::Everyone;
                        changed = true;

                    }


                    if (changed) {
                        cout << "The telegramCommends has been successfully configured, settings can be displayed using the \"bot-settings -l\" command." << endl;
                    } else {
                        cout << "The telegramCommends could NOT be configured. Please use one of the parameters \"Nobody, Admin, Everyone\"." << endl;
                    }
                } else if (shellCommand.at(1) == "--singleUseMode" && shellCommand.size() >= 3) {
                    bool changed = false;

                    if (shellCommand.at(3) == "Nobody") {
                        bot.settings.singleUseMode = telegramBot::Nobody;
                        changed = true;

                    } else if (shellCommand.at(3) == "Admin") {
                        if (bot.admin.useBotAdmin) {
                            bot.settings.singleUseMode = telegramBot::Admin;
                            changed = true;

                            if (bot.admin.admins.empty()) {
                                cout << "Note: No admin has been set up." << endl;
                            }
                        } else {
                            cout << "The \"Admin System\" setting is not enabled, please refer to the help page using the \"help bot-admin\" command." << endl;

                        }

                    } else if (shellCommand.at(3) == "Everyone") {
                        bot.settings.singleUseMode = telegramBot::Everyone;
                        changed = true;

                    }


                    if (changed) {
                        cout << "The singleUseMode has been successfully configured, settings can be displayed using the \"bot-settings -l\" command." << endl;
                    } else {
                        cout << "The singleUseMode could NOT be configured. Please use one of the parameters \"Nobody, Admin, Everyone\"." << endl;
                    }
                } else {
                    cout << commandHelp.at("bot-settings");

                }
            } else {
                cout << commandHelp.at("bot-settings");

            }

        } else if (shellCommand.at(0) == "bot-admin") {
            if (shellCommand.at(1) == "-l" || shellCommand.at(1) == "--list") {
                if (bot.admin.useBotAdmin) {
                    cout << "All Admins" << endl;
                    cout << "==========================" << endl;

                    if (bot.admin.admins.empty()) {
                        cout << "There are no admins here." << endl;
                    } else {
                        for (size_t i = 0; i < bot.admin.admins.size(); i++) {
                            comm::result::message::fromST adminInfo = bot.admin.admins[i];

                            cout << "|| id: " << adminInfo.id << endl;
                            cout << "| is_bot: " << adminInfo.is_bot << endl;
                            cout << "| first_name: " << adminInfo.first_name << endl;
                            cout << "| username: " << adminInfo.username << endl;
                            cout << "| language_code: " << adminInfo.language_code << endl;
                        }   
                    }
                } else {
                    cout << "The \"Admin System\" is not enabled, please refer to the help page using the \"help bot-admin\" command." << endl;

                }
            } else if (shellCommand.at(1) == "-e" || shellCommand.at(1) == "--enable") {
                bot.admin.useBotAdmin = true;
                cout << "\"Admin System\" is enabled." << endl;
            } else if (shellCommand.at(1) == "-d" || shellCommand.at(1) == "--disable") {
                bot.admin.useBotAdmin = false;
                cout << "\"Admin System\" ise disabled." << endl;
            } else if (shellCommand.at(1) == "-n" || shellCommand.at(1) == "--new") {

            }
        } else if (shellCommand.at(0) == "clear") {
            cout << clearScreen();

        } else if (shellCommand.at(0) == "exit") {
            break;

        } else {
            cout << "QTrade Telegram Shell: Unknown command: " << shellCommand[0] << endl;

        }


        cout << finishColor();
    }


    writeLogFile({"INFO", "main", "Program ended"});
    return 0;
}