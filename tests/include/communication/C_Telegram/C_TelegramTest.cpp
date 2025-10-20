#include <iostream>
#include <fstream>

#include "communication/C_Telegram.hpp"
#include "ExtraLog.hpp"

using namespace std;


string GlobalLogFile = "./data/QTrade.log";
namespace comm {
    string GlobalAPIUrlWithToken = "https://api.telegram.org/bot";
}


int main(int argc, char* argv[]) {
    writeLogFile({"INFO", "main", "Program started"});
    string functionName;  // getUpdates / sendMessage
    string messageParameter;


    // Check arguments
    // -h / --help      // Provides information about the operation of the program
    // -f / --function  // Specifies the function to be executed
    // -u / --url       // Specifies the URL to which the request will be sent
    // -t / --token     // Specifies the token so that request can be sent
    // --tokenFile      // Specifies the path to the token file to be securely accessed
    //
    // --message        // Specifies the "text" parameter in the sendMessage function
    for (size_t i = 0; i < argc; i++) {
        string arg = argv[i];

        if (arg == "-h" || arg == "--help") {
            cout << "QTrade comm::telegram Test Program" << endl;
            cout << "// -h / --help      // Provides information about the operation of the program" << endl;
            cout << "// -f / --function  // Specifies the function to be executed" << endl;
            cout << "// -u / --url       // Specifies the URL to which the request will be sent" << endl;
            cout << "// -t / --token     // Specifies the token so that request can be sent" << endl;
            cout << "// --tokenFile      // Specifies the path to the token file to be securely accessed" << endl;
            cout << "//" << endl;
            cout << "// --message        // Specifies the \"text\" parameter in the sendMessage function" << endl;


            return 0;

        } else if (arg == "-f" || arg == "--function") {
            functionName = argv[i + 1];

        } else if (arg == "-u" || arg == "--url") {
            comm::GlobalAPIUrlWithToken.insert(0, argv[i + 1]);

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

        } else if (arg == "--message") {
            messageParameter = argv[i + 1];
            
        }
    }

    // Functions
    if (functionName != "getUpdates" && functionName != "sendMessage") {
        cerr << "Please enter a suitable function name." << endl;
        return 1;
    }


    cout << "|| Parameters Setted To:" << endl;
    cout << "| functionName: " << functionName << endl;
    cout << "| GlobalAPIUrlWithToken: " << "<not-printed-for-security-reasons>" << endl;
    cout << "| messageParameter: " << messageParameter << endl;
    cout << endl;
    cout << "[Press Enter To Continue]" << endl;
    cin.ignore();
    cin.get();


    cout << endl << endl;

    int64_t lastUpdateID = 0;
    vector<comm::result> users = comm::getUpdates(lastUpdateID, comm::GlobalAPIUrlWithToken);

    for (size_t i = 0; i < users.size(); i++) {
        comm::result& currentUser = users[i];

        cout << "|| Index: " << i << endl;
        cout << "| update_id: " << currentUser.update_id << endl;
        cout << "| message" << endl;
        cout << "|  message_id: " << currentUser.message.message_id << endl;
        cout << "|  date: " << currentUser.message.date << endl;
        cout << "|  message_thread_id: " << currentUser.message.message_thread_id << endl;
        cout << "|  text: " << currentUser.message.text << endl;
        cout << "|  is_topic_message: " << currentUser.message.is_topic_message << endl;
        cout << "|  from" << endl;
        cout << "|   id: " << currentUser.message.from.id << endl;
        cout << "|   is_bot: " << currentUser.message.from.is_bot << endl;
        cout << "|   first_name: " << currentUser.message.from.first_name << endl;
        cout << "|   username: " << currentUser.message.from.username << endl;
        cout << "|   language_code: " << currentUser.message.from.language_code << endl;
        cout << "|  chat" << endl;
        cout << "|   id: " << currentUser.message.chat.id << endl;
        cout << "|   title: " << currentUser.message.chat.title << endl;
        cout << "|   first_name: " << currentUser.message.chat.first_name << endl;
        cout << "|   username: " << currentUser.message.chat.username << endl;
        cout << "|   is_forum: " << currentUser.message.chat.is_forum << endl;
        cout << "|   type: " << currentUser.message.chat.type << endl;
        cout << "|  entities" << endl;
        for (size_t i = 0; i < currentUser.message.entity.size(); i++) {
            comm::result::message::entitiesST& entities = currentUser.message.entity[i];

            cout << "|   offset: " << entities.offset << endl;
            cout << "|   length: " << entities.length << endl;
            cout << "|   type: " << entities.type << endl;
        }
        cout << endl;
    }


    if (functionName == "getUpdates") {
        cout << "Total Users: " << users.size() << endl;
        return 0;

    } else if (functionName == "sendMessage") {
        string userInput;
        size_t userIndex;

        cout << "|| Enter the \"index\" of the user you want to send a message to" << endl;
        cout << "> ";
        cin >> userInput;

        cout << endl;


        try {
            userIndex = stoi(userInput);

        } catch (invalid_argument&) {
            cerr << "Invalid input, please enter a valid number";
            return 1;

        }

        if (comm::sendMessage(messageParameter, users[userIndex], "&reply_to_message_id=" + std::to_string(users[userIndex].message.message_id))) {
            cout << "Message sent" << endl;
            return 0;

        } else {
            cout << "An error occurred while sending the message" << endl;
            return 1;

        }
    }


    writeLogFile({"INFO", "main", "Program ended"});
    return 0;
}
