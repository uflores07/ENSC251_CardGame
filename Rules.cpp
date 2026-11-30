#include "Rules.h"
#include "Card.h"

#include <vector>
using namespace std;


// Checks if allowed to hit
// Uses flags in Hand object to determine hand states
bool Rules::isLegalHit(const Hand &h)
{
    return !h.isFinished() && !h.isBust() && h.getTotal() < 21;
}

// Checks if allowed to stand
bool Rules::isLegalStand(const Hand &h)
{
    return !h.isFinished() && !h.isBust();
}

// Checks if allowed to double
bool Rules::isLegalDouble(const Hand &h)
{
    return !h.isFinished() && h.canDouble();
}

// Checks if allowed to split
bool Rules::isLegalSplit(const Hand &h, int currentHandsAtSeat)
{
    if (h.isFinished() || !h.canSplit())
        return false;

    if (currentHandsAtSeat >= MAX_HANDS_PER_SEAT)
        return false;

    vector<Card> cards = h.getCards();

    // Aces cant be split again
    if (h.isFromSplit() && cards[0].getValue() == 11)
        //only have to check the first index because splitting needs 2 identical cards
        return false;

    return true;
} 

// Checks if allowed to make insurance bet
bool Rules::isLegalInsurance(const Hand &h)
{
    return !h.isFinished() && h.getCards().size() == 2;
    // hand size must be 2
    // insurance only offered before player has made any other action
}