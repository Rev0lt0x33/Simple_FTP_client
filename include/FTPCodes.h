//
// Created by Rev0lt on 01.12.2024.
//

#ifndef FTPCODES_H
#define FTPCODES_H

enum class CODES {
    PASV,
    INVALID,
    LIST,
    LOGGEDIN
};

inline std::unordered_map<std::string,CODES> FtpCodesMap= {
    {"227",CODES::PASV},
    {"LIS",CODES::LIST},
    {"230",CODES::LOGGEDIN}

};
#endif //FTPCODES_H
