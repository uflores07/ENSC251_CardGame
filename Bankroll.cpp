#include "Bankroll.h"

// Constructor
Bankroll::Bankroll(int initialCents)
    :balanceCents(initialCents)
{
}

// Destructor
Bankroll::~Bankroll()
{
}

// Checks if player has enough money to make the bet
bool Bankroll::canAfford(int cents) const
{
    return cents >= 0 && balanceCents >= cents;
    // bet cant be negative
    // balance must be greater or equal to the bet
}

// If player can afford, deduct bet from bankroll
void Bankroll::deduct(int cents)
{
    if (canAfford(cents))
    {
        balanceCents -= cents;
    }
}

// Adds money to bankroll
void Bankroll::add(int cents)
{
    if (cents > 0)
    {
        balanceCents += cents;
    }
}

// Returns players bankroll balance in cents
int Bankroll::getBalanceCents() const
{
    return balanceCents;
}