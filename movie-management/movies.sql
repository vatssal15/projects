CREATE DATABASE IF NOT EXISTS myproject;
USE myproject;

CREATE TABLE IF NOT EXISTS movies
(
    movieid INT PRIMARY KEY AUTO_INCREMENT,
    title VARCHAR(100),
    category VARCHAR(100),
    genre VARCHAR(100),
    interest VARCHAR(100),
    actors VARCHAR(100),
    producer VARCHAR(100),
    releaseyear INT
);

INSERT INTO movies(movieid, title, category, genre, interest, actors, producer, releaseyear)
VALUES
(101,'3 Idiots','Bollywood','Comedy','Education','Aamir Khan, R Madhavan','Vidhu Vinod Chopra',2009),
(102,'Interstellar','Hollywood','Sci-Fi','Space','Matthew McConaughey, Anne Hathaway','Emma Thomas',2014),
(103,'Dangal','Bollywood','Drama','Sports','Aamir Khan, Fatima Sana Shaikh','Aamir Khan',2016);