#include "Payout.h"

Payout::Result Payout::determineResult(const Hand &playerHand, const Hand &dealerHand)
{
    if(playerHand.isBust())
        return LOSS;

    if(playerHand.isBlackjack() && dealerHand.isBlackjack())
        return PUSH;

    if(dealerHand.isBust())
        return WIN;
    
    if(playerHand.isBlackjack())
        return WIN;

    if (dealerHand.isBlackjack())
        return LOSS;
    
    if (playerHand.getTotal() > dealerHand.getTotal())
        return WIN;

    if (playerHand.getTotal() < dealerHand.getTotal())
        return LOSS;

    // otherwise hands are tied so push
    return PUSH
}

int Payout::calculateWinnings(Result r, int betAmount)
{

}

int Payout::calculateInsurancePayout(int insuranceBetAmount)
{
    
}