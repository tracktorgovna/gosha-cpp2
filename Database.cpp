#include "Database.hpp"
#include <iostream>

using namespace std;

PhishDB::PhishDB(std::string db_name) {
    if (sqlite3_open(db_name.c_str(), &db) != SQLITE_OK) {
        last_error = sqlite3_errmsg(db);
    }
}

PhishDB::~PhishDB() {
    sqlite3_close(db);
}

bool PhishDB::init_tables() {
    const char* sql = "CREATE TABLE IF NOT EXISTS victims ("
                      "id INTEGER PRIMARY KEY AUTOINCREMENT,"
                      "email TEXT NOT NULL,"
                      "click_count INTEGER DEFAULT 0,"
                      "last_seen DATETIME DEFAULT CURRENT_TIMESTAMP);";
    char* err_msg = nullptr;
    if (sqlite3_exec(db, sql, nullptr, nullptr, &err_msg) != SQLITE_OK) {
        last_error = err_msg;
        sqlite3_free(err_msg);
        return false;
    }
    return true;
}

bool PhishDB::add_victim(const std::string& email) {
    string sql = "INSERT INTO victims (email, click_count) VALUES ('" + email + "', 0);";
    char* err_msg = nullptr;
    if (sqlite3_exec(db, sql.c_str(), nullptr, nullptr, &err_msg) != SQLITE_OK) {
        last_error = err_msg;
        sqlite3_free(err_msg);
        return false;
    }
    return true;
}

bool PhishDB::add_click(int victim_id) {
    string sql = "UPDATE victims SET click_count = click_count + 1 WHERE id = " + to_string(victim_id) + ";";
    char* err_msg = nullptr;
    if (sqlite3_exec(db, sql.c_str(), nullptr, nullptr, &err_msg) != SQLITE_OK) {
        last_error = err_msg;
        sqlite3_free(err_msg);
        return false;
    }
    return true;
}

// УДАЛЕНИЕ ОДНОЙ ЖЕРТВЫ ПО ID
bool PhishDB::delete_victim(int victim_id) {
    string sql = "DELETE FROM victims WHERE id = " + to_string(victim_id) + ";";
    char* err_msg = nullptr;
    if (sqlite3_exec(db, sql.c_str(), nullptr, nullptr, &err_msg) != SQLITE_OK) {
        last_error = err_msg;
        sqlite3_free(err_msg);
        return false;
    }
    return true;
}

// ПОЛНАЯ ОЧИСТКА ТАБЛИЦЫ И СБРОС ID
bool PhishDB::clear_all_victims() {
    // Удаляем данные и сбрасываем внутренний счетчик SQLite
    const char* sql = "DELETE FROM victims; DELETE FROM sqlite_sequence WHERE name='victims';";
    char* err_msg = nullptr;
    if (sqlite3_exec(db, sql, nullptr, nullptr, &err_msg) != SQLITE_OK) {
        last_error = err_msg;
        sqlite3_free(err_msg);
        return false;
    }
    return true;
}

std::vector<Victim> PhishDB::get_all_victims() {
    std::vector<Victim> victims;
    const char* sql = "SELECT * FROM victims;";
    sqlite3_stmt* stmt;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) == SQLITE_OK) {
        while (sqlite3_step(stmt) == SQLITE_ROW) {
            Victim v;
            v.id = sqlite3_column_int(stmt, 0);
            v.email = (const char*)sqlite3_column_text(stmt, 1);
            v.click_count = sqlite3_column_int(stmt, 2);
            const char* date = (const char*)sqlite3_column_text(stmt, 3);
            v.last_seen = date ? date : "";
            victims.push_back(v);
        }
    }
    sqlite3_finalize(stmt);
    return victims;
}

std::string PhishDB::get_last_error() {
    return last_error;
}
