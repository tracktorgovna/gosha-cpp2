#ifndef PhishLogic_hpp
#define PhishLogic_hpp

#include <string>
#include "Database.hpp"

class PhishEngine {
public:
    PhishEngine(PhishDB& database);
    bool run_add_target(const std::string& email);
    std::string generate_apple_template(std::string email);
    void export_report(std::string filename);
    std::string get_log();
private:
    PhishDB& db;
    std::string last_log;
    bool is_valid_email(const std::string& email);
};

#endif
