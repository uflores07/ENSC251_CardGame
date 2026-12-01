#include "Payout.h"

// Determines outcomes of player-dealer hand combinations
Payout::Result Payout::determineResult(const Hand &playerHand, const Hand &dealerHand)
{
    if(playerHand.isBust())
        return LOSS;

    if(playerHand.isBlackjack() && dealerHand.isBlackjack())
        return PUSH;

    if(playerHand.isBlackjack())
        return BLACKJACK; // pays 3:2
    
    if(dealerHand.isBust())
        return WIN;

    if (dealerHand.isBlackjack())
        return LOSS;
    
    if (playerHand.getTotal() > dealerHand.getTotal())
        return WIN;

    if (playerHand.getTotal() < dealerHand.getTotal())
        return LOSS;

    // otherwise hands are tied so push
    return PUSH;
}

// Determines payout based on round outcome
int Payout::calculateWinnings(Result r, int betAmount)
{
    switch(r)
    {
        case BLACKJACK:
            return betAmount + (betAmount * 3)/2;
        
        case WIN:
            return betAmount * 2;

        case PUSH:
            return betAmount;

        case LOSS:
            return 0;
    }
    return 0;
}

// Calculates insurance payout
int Payout::calculateInsurancePayout(int insuranceBetAmount)
{
    return insuranceBetAmount * 3;
}