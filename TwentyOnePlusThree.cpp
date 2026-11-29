// TwentyOnePlusThree.cpp - player's 2 cards + dealer upcard as a poker hand
// suited trips 100, straight flush 40, trips 30, straight 10, flush 5

#include "TwentyOnePlusThree.h"
#include <algorithm>
#include <string>

using namespace std;

namespace {

// Card has no getRank/getSuit so read them from toString(), e.g. "10S"

// J=11 Q=12 K=13 A=14
int rankOf(const Card& c) {
    string s = c.toString();
    string r = s.substr(0, s.size() - 1);
    if (r == "A") return 14;
    if (r == "K") return 13;
    if (r == "Q") return 12;
    if (r == "J") return 11;
    return stoi(r);
}

char suitOf(const Card& c) {
    return c.toString().back();
}

// ace can be high (Q K A) or low (A 2 3)
bool isStraight(int low, int mid, int high) {
    if (mid == low + 1 && high == mid + 1) {
        return true;
    }
    return low == 2 && mid == 3 && high == 14;
}

} // namespace

TwentyOnePlusThree::TwentyOnePlusThree(int minBet, int maxBet)
    : SideBet("21+3", minBet, maxBet) {}

TwentyOnePlusThree::~TwentyOnePlusThree() {}

int TwentyOnePlusThree::calculatePayout(Card playerCard1, Card playerCard2, Card dealerUpcard) {
    int r[3] = { rankOf(playerCard1), rankOf(playerCard2), rankOf(dealerUpcard) };
    sort(r, r + 3);

    char s1 = suitOf(playerCard1);
    char s2 = suitOf(playerCard2);
    char s3 = suitOf(dealerUpcard);

    bool flush    = (s1 == s2 && s2 == s3);
    bool trips    = (r[0] == r[1] && r[1] == r[2]);
    bool straight = isStraight(r[0], r[1], r[2]);

    int multiplier = 0;
    if (trips && flush) {
        multiplier = 100;   // possible with 6 decks
    } else if (straight && flush) {
        multiplier = 40;
    } else if (trips) {
        multiplier = 30;
    } else if (straight) {
        multiplier = 10;
    } else if (flush) {
        multiplier = 5;
    }

    if (multiplier == 0) {
        return 0;
    }
    return wager + wager * multiplier;
}
