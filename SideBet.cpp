// SideBet.cpp - base class for the side bets
// win = wager + wager * multiplier, loss = 0

#include "SideBet.h"

using namespace std;

SideBet::SideBet(string betName, int minBet, int maxBet)
    : name(betName), minimumBet(minBet), maximumBet(maxBet), wager(0) {}

SideBet::~SideBet() {}

// keep the bet inside the limits
void SideBet::placeBet(int amount) {
    if (amount < minimumBet) {
        amount = minimumBet;
    }
    if (amount > maximumBet) {
        amount = maximumBet;
    }
    wager = amount;
}

int SideBet::getWager() const {
    return wager;
}

string SideBet::getName() const {
    return name;
}
