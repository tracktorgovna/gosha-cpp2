#ifndef Database_hpp
#define Database_hpp

#include <sqlite3.h>
#include <string>
#include <vector>

struct Victim {
    int id;
    std::string email;
    int click_count;
    std::string last_seen;
};

class PhishDB {
public:
    PhishDB(std::string db_name);
    ~PhishDB();
    
    bool init_tables();
    bool add_victim(const std::string& email);
    bool add_click(int victim_id);
    bool delete_victim(int victim_id);
    bool clear_all_victims();
    
    std::vector<Victim> get_all_victims();
    std::string get_last_error();

private:
    sqlite3* db;
    std::string last_error;
};

#endif
