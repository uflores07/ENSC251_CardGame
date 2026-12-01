#include "Seat.h"

#include <vector>
using namespace std;

// Constructor
Seat::Seat(int number)
    : seatNumber(number), owner(nullptr), insuranceBet(0)
{
}

// Destructor
Seat::~Seat()
{
}

// Gives the seat an owner
void Seat::assignPlayer(Player* p)
{
    owner = p;

    if (owner != nullptr)
        owner->addSeat(seatNumber);
}

// Clears the seat
void Seat::clearSeat()
{
    sideBets.clear();
    hands.clear();
    insuranceBet = 0;
    owner = nullptr;
}

// Checks if seat is occupied
bool Seat::isOccupied() const
{
    return owner != nullptr;
}

// Returns player in the seat
Player* Seat::getPlayer() const
{
    return owner;
}

// Adds a hand to the seat
void Seat::addHand(Hand h)
{
    hands.push_back(h);
}

// Returns a reference to a hand
Hand &Seat::getHand(int index)
{
    return hands.at(index);
}

// Returns number of hands at the seat
int Seat::getNumHands() const
{
    return hands.size();
}

// Splits a hand
void Seat::splitHand(int handIndex)
{
    Hand &original = hands.at(handIndex);

    // save second card
    Card c2 = original.removeSecondCard();

    // make new hand with c2
    // use the same bet amount
    Hand hNew(original.getBet());
    hNew.addCard(c2);

    // flag both hands with split
    original.setFromSplit(true);
    hNew.setFromSplit(true);

    // add the new hand to the hands vector
    // should be right after the original hand
    hands.insert(hands.begin() + handIndex +1, hNew);

}

// Set insurance bet
void Seat::setInsuranceBet(int amount)
{
    insuranceBet = amount;
}

// Returns insurance bet
int Seat::getInsuranceBet() const
{
    return insuranceBet;
}

// Make a side bet on a seat
void Seat::addSideBet(SideBet* sb)
{
    if(sb != nullptr)
        sideBets.push_back(sb);
}

// Returns all current side bets
vector<SideBet*> Seat::getSideBets() const
{
    return sideBets;
}
