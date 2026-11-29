// PerfectPairs.cpp - perfect pair 25, colour pair 12, mixed pair 6

#include "PerfectPairs.h"
#include <string>

using namespace std;

namespace {

// Card has no getRank/getSuit so read them from toString(), e.g. "10S"

string rankOf(const Card& c) {
    string s = c.toString();
    return s.substr(0, s.size() - 1);
}

char suitOf(const Card& c) {
    string s = c.toString();
    return s.back();
}

bool isRed(char suit) {
    return suit == 'H' || suit == 'D';
}

} // namespace

PerfectPairs::PerfectPairs(int minBet, int maxBet)
    : SideBet("Perfect Pairs", minBet, maxBet) {}

PerfectPairs::~PerfectPairs() {}

int PerfectPairs::calculatePayout(Card playerCard1, Card playerCard2, Card dealerUpcard) {
    (void)dealerUpcard;   // unused

    int multiplier = 0;

    if (rankOf(playerCard1) == rankOf(playerCard2)) {
        char s1 = suitOf(playerCard1);
        char s2 = suitOf(playerCard2);

        if (s1 == s2) {
            multiplier = 25;   // same suit
        } else if (isRed(s1) == isRed(s2)) {
            multiplier = 12;   // same colour
        } else {
            multiplier = 6;
        }
    }

    if (multiplier == 0) {
        return 0;
    }
    return wager + wager * multiplier;
}
