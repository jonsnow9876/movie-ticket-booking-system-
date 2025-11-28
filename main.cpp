#include "crow_all.h"
#include "sqlite3.h"
#include <iostream>

int main() {
    crow::App<crow::CORSHandler> app;
    
    // Configure CORS
    auto& cors = app.get_middleware<crow::CORSHandler>();
    cors.global()
        .origin("*")
        .methods("GET"_method, "POST"_method, "OPTIONS"_method)
        .headers("Content-Type", "Accept");

    sqlite3 *db;

    // Open DB
    if (sqlite3_open("movies.db", &db)) {
        std::cerr << "Error opening DB: " << sqlite3_errmsg(db) << std::endl;
        return 1;
    }
    std::cout << "[SERVER] Database opened: movies.db\n";

    // ROOT
    CROW_ROUTE(app, "/")
    ([](){
        return "Cinema Ticket Booking API Running";
    });

    // GET /movies
    CROW_ROUTE(app, "/movies")
    ([db](){
        crow::json::wvalue data;
        sqlite3_stmt* stmt;

        std::string sql = "SELECT id, title, genre, seats, price FROM movies;";
        sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, 0);

        int i = 0;
        while (sqlite3_step(stmt) == SQLITE_ROW) {
            data[i]["id"] = sqlite3_column_int(stmt, 0);
            data[i]["title"] = (const char*)sqlite3_column_text(stmt, 1);
            data[i]["genre"] = (const char*)sqlite3_column_text(stmt, 2);
            data[i]["seats"] = sqlite3_column_int(stmt, 3);
            data[i]["price"] = sqlite3_column_int(stmt, 4);
            i++;
        }

        sqlite3_finalize(stmt);
        return crow::response(data);
    });

    // POST /book → Book a movie
    CROW_ROUTE(app, "/book").methods("POST"_method)
    ([db](const crow::request& req){
        auto body = crow::json::load(req.body);
        if (!body) {
            crow::json::wvalue error;
            error["success"] = false;
            error["message"] = "Invalid JSON";
            return crow::response(400, error);
        }

        try {
            int movie_id = body["movie_id"].i();
            int seats = body["seats"].i();
            std::string name = body["name"].s();
            std::string email = body["email"].s();

            if (seats <= 0) {
                crow::json::wvalue error;
                error["success"] = false;
                error["message"] = "Invalid number of seats";
                return crow::response(400, error);
            }

            sqlite3_exec(db, "BEGIN TRANSACTION", 0, 0, 0);

            // Step 1: Check movie availability
            sqlite3_stmt* check_stmt;
            std::string check_sql = "SELECT seats, price FROM movies WHERE id = ?";
            sqlite3_prepare_v2(db, check_sql.c_str(), -1, &check_stmt, 0);
            sqlite3_bind_int(check_stmt, 1, movie_id);

            int available_seats = 0;
            int price = 0;

            if (sqlite3_step(check_stmt) == SQLITE_ROW) {
                available_seats = sqlite3_column_int(check_stmt, 0);
                price = sqlite3_column_int(check_stmt, 1);
            } else {
                sqlite3_finalize(check_stmt);
                sqlite3_exec(db, "ROLLBACK", 0, 0, 0);
                crow::json::wvalue error;
                error["success"] = false;
                error["message"] = "Movie not found";
                return crow::response(404, error);
            }
            sqlite3_finalize(check_stmt);

            if (available_seats < seats) {
                sqlite3_exec(db, "ROLLBACK", 0, 0, 0);
                crow::json::wvalue error;
                error["success"] = false;
                error["message"] = "Not enough seats available";
                error["available"] = available_seats;
                return crow::response(400, error);
            }

            // Step 2: Update seat count
            sqlite3_stmt* update_stmt;
            std::string update_sql = "UPDATE movies SET seats = seats - ? WHERE id = ?";
            sqlite3_prepare_v2(db, update_sql.c_str(), -1, &update_stmt, 0);
            sqlite3_bind_int(update_stmt, 1, seats);
            sqlite3_bind_int(update_stmt, 2, movie_id);

            int update_result = sqlite3_step(update_stmt);
            sqlite3_finalize(update_stmt);

            if (update_result != SQLITE_DONE) {
                sqlite3_exec(db, "ROLLBACK", 0, 0, 0);
                crow::json::wvalue error;
                error["success"] = false;
                error["message"] = "Failed updating seats";
                return crow::response(500, error);
            }

            // Step 3: Insert booking record
            int total_price = price * seats;

            sqlite3_stmt* insert_stmt;
            std::string insert_sql =
                "INSERT INTO bookings (movie_id, name, email, seats_booked, total_price) VALUES (?, ?, ?, ?, ?)";
            sqlite3_prepare_v2(db, insert_sql.c_str(), -1, &insert_stmt, 0);

            sqlite3_bind_int(insert_stmt, 1, movie_id);
            sqlite3_bind_text(insert_stmt, 2, name.c_str(), -1, SQLITE_TRANSIENT);
            sqlite3_bind_text(insert_stmt, 3, email.c_str(), -1, SQLITE_TRANSIENT);
            sqlite3_bind_int(insert_stmt, 4, seats);
            sqlite3_bind_int(insert_stmt, 5, total_price);

            int insert_result = sqlite3_step(insert_stmt);
            int booking_id = sqlite3_last_insert_rowid(db);
            sqlite3_finalize(insert_stmt);

            if (insert_result != SQLITE_DONE) {
                sqlite3_exec(db, "ROLLBACK", 0, 0, 0);
                crow::json::wvalue error;
                error["success"] = false;
                error["message"] = "Failed to create booking";
                return crow::response(500, error);
            }

            sqlite3_exec(db, "COMMIT", 0, 0, 0);

            crow::json::wvalue response;
            response["success"] = true;
            response["message"] = "Movie booked successfully!";
            response["booking_id"] = booking_id;
            response["name"] = name;
            response["seats"] = seats;
            response["total_price"] = total_price;

            return crow::response(200, response);

        } catch (...) {
            sqlite3_exec(db, "ROLLBACK", 0, 0, 0);
            crow::json::wvalue error;
            error["success"] = false;
            error["message"] = "Server error";
            return crow::response(500, error);
        }
    });

    // GET /bookings
    CROW_ROUTE(app, "/bookings")
    ([db](){
        crow::json::wvalue rows;
        sqlite3_stmt* stmt;

        std::string sql =
            "SELECT booking_id, movie_id, name, email, seats_booked, total_price, booking_date "
            "FROM bookings ORDER BY booking_date DESC";

        sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, 0);

        int i = 0;
        while (sqlite3_step(stmt) == SQLITE_ROW) {
            rows[i]["booking_id"] = sqlite3_column_int(stmt, 0);
            rows[i]["movie_id"] = sqlite3_column_int(stmt, 1);
            rows[i]["name"] = (const char*)sqlite3_column_text(stmt, 2);
            rows[i]["email"] = (const char*)sqlite3_column_text(stmt, 3);
            rows[i]["seats_booked"] = sqlite3_column_int(stmt, 4);
            rows[i]["total_price"] = sqlite3_column_int(stmt, 5);
            rows[i]["booking_date"] = (const char*)sqlite3_column_text(stmt, 6);
            i++;
        }

        sqlite3_finalize(stmt);
        return crow::response(rows);
    });

    std::cout << "[SERVER] Running at http://localhost:8080\n";
    app.port(8080).multithreaded().run();

    sqlite3_close(db);
    return 0;
}
