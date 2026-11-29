// ConsoleUI.cpp - all the input and output for the game
// needs "friend class ConsoleUI;" in Table.h

#include "Table.h"
#include "ConsoleUI.h"
#include <iostream>
#include <string>
#include <vector>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <stdexcept>

using namespace std;

namespace {

// cents to dollars, 123450 -> "$1,234.50"
string formatMoney(long long cents) {
    bool negative = cents < 0;
    if (negative) {
        cents = -cents;
    }

    string dollars = to_string(cents / 100);
    int leftover = static_cast<int>(cents % 100);

    // comma every 3 digits
    for (int i = static_cast<int>(dollars.size()) - 3; i > 0; i -= 3) {
        dollars.insert(i, ",");
    }

    string centText = (leftover < 10 ? "0" : "") + to_string(leftover);
    return (negative ? "-$" : "$") + dollars + "." + centText;
}

// strip whitespace
string trim(const string& s) {
    size_t start = s.find_first_not_of(" \t\r\n");
    if (start == string::npos) {
        return "";
    }
    size_t end = s.find_last_not_of(" \t\r\n");
    return s.substr(start, end - start + 1);
}

// read a line, quit on Ctrl+D
string readLine() {
    string line;
    if (!getline(cin, line)) {
        cout << "\nInput closed. Goodbye!" << endl;
        exit(0);
    }
    return trim(line);
}

string cardsText(const vector<Card>& cards) {
    string text;
    for (size_t i = 0; i < cards.size(); ++i) {
        if (i > 0) {
            text += " ";
        }
        text += cards[i].toString();
    }
    return text;
}

// "20", "soft 17", "BLACKJACK" or "24 BUST"
string totalText(const Hand& h) {
    if (h.isBlackjack()) {
        return "BLACKJACK";
    }
    string text = to_string(h.getTotal());
    if (h.isBust()) {
        return text + " BUST";
    }
    if (h.isSoft()) {
        return "soft " + text;
    }
    return text;
}

} // namespace

ConsoleUI::ConsoleUI() {}

ConsoleUI::~ConsoleUI() {}

int ConsoleUI::promptForInt(string prompt, int min, int max) {
    if (max < min) {
        max = min;   // avoid infinite loop
    }

    while (true) {
        cout << prompt << " [" << min << "-" << max << "]: ";
        string line = readLine();

        try {
            size_t used = 0;
            int value = stoi(line, &used);

            if (used != line.size()) {
                // stuff after the number like "12abc"
                cout << "Please enter a whole number only." << endl;
            } else if (value < min || value > max) {
                cout << "Please enter a number from " << min << " to " << max << "." << endl;
            } else {
                return value;
            }
        } catch (const invalid_argument&) {
            cout << "That is not a number. Try again." << endl;
        } catch (const out_of_range&) {
            cout << "That number is too large. Try again." << endl;
        }
    }
}

double ConsoleUI::promptForDouble(string prompt, double min, double max) {
    if (max < min) {
        max = min;
    }

    while (true) {
        cout << prompt << " ";
        string line = readLine();

        if (!line.empty() && line[0] == '$') {
            line.erase(0, 1);
        }

        try {
            size_t used = 0;
            double value = stod(line, &used);

            size_t dotPos = line.find('.');
            bool tooManyDecimals = (dotPos != string::npos && line.size() - dotPos - 1 > 2);

            if (used != line.size() || !isfinite(value)) {
                cout << "Please enter a valid dollar amount." << endl;
            } else if (tooManyDecimals) {
                cout << "Please enter at most 2 decimal places (cents)." << endl;
            } else if (value < min - 1e-9 || value > max + 1e-9) {
                cout << "Please enter an amount from "
                     << formatMoney(llround(min * 100.0)) << " to "
                     << formatMoney(llround(max * 100.0)) << "." << endl;
            } else {
                return value;
            }
        } catch (const invalid_argument&) {
            cout << "That is not a number. Try again." << endl;
        } catch (const out_of_range&) {
            cout << "That number is too large. Try again." << endl;
        }
    }
}

string ConsoleUI::promptForString(string prompt) {
    while (true) {
        cout << prompt << " ";
        string line = readLine();
        if (!line.empty()) {
            return line;
        }
        cout << "Please enter something." << endl;
    }
}

bool ConsoleUI::promptForYesNo(string prompt) {
    while (true) {
        cout << prompt << " (y/n): ";
        string line = readLine();

        for (char& ch : line) {
            ch = static_cast<char>(tolower(static_cast<unsigned char>(ch)));
        }

        if (line == "y" || line == "yes") {
            return true;
        }
        if (line == "n" || line == "no") {
            return false;
        }
        cout << "Please answer y or n." << endl;
    }
}

// 1 = hit, 2 = stand, 3 = double, 4 = split (only allowed ones are shown)
int ConsoleUI::promptForMove(string prompt, bool canDouble, bool canSplit) {
    string menu = "1) Hit  2) Stand";
    if (canDouble) {
        menu += "  3) Double";
    }
    if (canSplit) {
        menu += "  4) Split";
    }

    while (true) {
        cout << prompt << endl << "  " << menu << endl << "> ";
        string line = readLine();

        try {
            size_t used = 0;
            int move = stoi(line, &used);

            bool allowed = used == line.size() &&
                           (move == 1 || move == 2 ||
                            (move == 3 && canDouble) ||
                            (move == 4 && canSplit));
            if (allowed) {
                return move;
            }
        } catch (const invalid_argument&) {
        } catch (const out_of_range&) {
        }
        cout << "Please pick one of the moves shown." << endl;
    }
}

void ConsoleUI::displayTable(const Table& t) {
    cout << "\n========== TABLE ==========" << endl;

    for (size_t i = 0; i < t.seats.size(); ++i) {
        // getHand() isn't const so cast it, we only read from it
        Seat& seat = const_cast<Seat&>(t.seats[i]);
        if (!seat.isOccupied()) {
            continue;
        }

        Player* owner = seat.getPlayer();
        cout << "Seat " << (i + 1) << " - " << owner->getName()
                  << "  (bankroll " << formatMoney(owner->getBankroll()->getBalanceCents()) << ")"
                  << endl;

        for (int h = 0; h < seat.getNumHands(); ++h) {
            const Hand& hand = seat.getHand(h);
            cout << "   Hand " << (h + 1) << ": " << cardsText(hand.getCards())
                      << "  total " << totalText(hand)
                      << "  bet " << formatMoney(hand.getBet());
            if (hand.isDoubled()) {
                cout << " (doubled)";
            }
            cout << endl;
        }

        for (SideBet* sb : seat.getSideBets()) {
            cout << "   " << sb->getName() << ": " << formatMoney(sb->getWager()) << endl;
        }

        if (seat.getInsuranceBet() > 0) {
            cout << "   Insurance: " << formatMoney(seat.getInsuranceBet()) << endl;
        }
    }

    cout << "===========================" << endl;
}

void ConsoleUI::displayHand(const Hand& h, string ownerName) {
    cout << ownerName << ": " << cardsText(h.getCards())
              << "  total " << totalText(h)
              << "  bet " << formatMoney(h.getBet()) << endl;
}

// hole card shows as [?] until revealed
void ConsoleUI::displayDealer(const Dealer& d, bool hideHoleCard) {
    Hand hand = d.getHand();
    vector<Card> cards = hand.getCards();

    cout << "Dealer: ";
    if (cards.empty()) {
        cout << "(no cards)" << endl;
        return;
    }

    if (hideHoleCard) {
        cout << cards[0].toString();
        if (cards.size() > 1) {
            cout << " [?]";
        }
        cout << "  showing " << cards[0].getValue() << endl;
    } else {
        cout << cardsText(cards) << "  total " << totalText(hand) << endl;
    }
}

void ConsoleUI::displayBankrolls(const vector<Player>& players) {
    cout << "\n--- Bankrolls ---" << endl;
    for (const Player& p : players) {
        // getBankroll() isn't const, use a copy
        Player copy = p;
        cout << "  " << copy.getName() << ": "
                  << formatMoney(copy.getBankroll()->getBalanceCents()) << endl;
    }
    cout << "-----------------" << endl;
}

void ConsoleUI::displayMessage(string msg) {
    cout << msg << endl;
}
