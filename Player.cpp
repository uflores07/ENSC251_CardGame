#include "Player.h"

using namespace std;

// Constructor
Player::Player(string playerName)
    : name(playerName)
{
}

// Destructor
Player::~Player()
{
}

// Returns players name
string Player::getName() const
{
    return name;
}

// Returns pointer to the players bankroll
Bankroll* Player::getBankroll()
{
    return &bankroll;
} 

// Adds a seat to the players active seats
void Player::addSeat(int seatNumber)
{
    activeSeats.push_back(seatNumber);
}

// Clear all active seats
void Player::clearSeats()
{
    activeSeats.clear();
}

vector<int> Player::getSeats() const
{
    return activeSeats;
}