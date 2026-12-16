GetRankd!

Developer:  Logan Rutter
Course: CS1121 - Computer Science II

Overview

GetRankd! is a Rocket League game/series analysis tool that allows users to interact with and analyze individual matches and series scores within the website

Features
- Rocket League Replay Importing
- Match analysis
- Custom player rating algorithm
- Series rankings / score
- Individual player statistics
- Player comparisons
- Top 5 individual player performances
- Interactive performance graphs

Implemented data structures and algorithms

- Vectors: Stores matches and player stats
- Hash Tables: Store, retrieve, and compare player statistics
- Priority queues: Rank individual performances and series ratings
- Linear search: Locate matches
- Rating algorithm: Calculate performance ratings for each player

Requirments for use

- C++17 compatible compiler
- Python 3
- Web browser
- rrrocket (for importing .replay files from Rocket League)

Installation

Download or clone this repository:

rrrocket download: https://github.com/nickbabcock/rrrocket/releases
- Extract into project directory

Compilation
g++ -std=c++17 GetRankd.cpp -o GetRankd.exe

Run the website
python launch_ui.py

Project Files
GetRankd.cpp – C++ analytics engine

dashboard.html – Frontend interface

launch_ui.py – Local web server

import_replays.py – Replay conversion

sample_stats.csv – Sample testing data

START_HERE.txt – Additional setup instructions

Limitations

Player rating formula is custom and experimental
Demos cannot be calculated

Acknowledgments

Replay parsing provided by rrrocket

AI assistence in front end coding as well as replay parsing development and debugging
