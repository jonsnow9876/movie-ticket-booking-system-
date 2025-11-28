DROP TABLE IF EXISTS movies;

CREATE TABLE movies (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    title TEXT NOT NULL,
    genre TEXT NOT NULL,
    seats INTEGER NOT NULL,
    price INTEGER NOT NULL
);

INSERT INTO movies (title, genre, seats, price) VALUES ("Avengers: Endgame", "Action/Sci-Fi", 120, 250);
INSERT INTO movies (title, genre, seats, price) VALUES ("The Conjuring 2", "Horror", 80, 200);
INSERT INTO movies (title, genre, seats, price) VALUES ("Interstellar", "Sci-Fi/Drama", 100, 300);
INSERT INTO movies (title, genre, seats, price) VALUES ("3 Idiots", "Comedy/Drama", 150, 180);
INSERT INTO movies (title, genre, seats, price) VALUES ("Inception", "Sci-Fi/Thriller", 100, 280);
INSERT INTO movies (title, genre, seats, price) VALUES ("KGF: Chapter 2", "Action", 140, 220);
INSERT INTO movies (title, genre, seats, price) VALUES ("Joker", "Thriller/Drama", 90, 260);

DROP TABLE IF EXISTS bookings;

CREATE TABLE bookings (
    booking_id INTEGER PRIMARY KEY AUTOINCREMENT,
    movie_id INTEGER NOT NULL,
    name TEXT NOT NULL,
    email TEXT NOT NULL,
    seats_booked INTEGER NOT NULL,
    total_price INTEGER NOT NULL,
    booking_date TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
    FOREIGN KEY (movie_id) REFERENCES movies(id)
);
