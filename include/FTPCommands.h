//
// Created by Student on 12.11.2024.
//

#ifndef FTPCOMMANDS_H
#define FTPCOMMANDS_H
#include <string>
#include <unordered_map>
static const std::unordered_map<std::string,std::string> FtpCommands = {
    {"MKDIR","MKD"},
    {"RMDIR","RMD"},
    {"LS","LIST"},
    {"RM","DELE"},
    {"CP","CP"},
    {"MV","MV"}

};



#endif //FTPCOMMANDS_H
