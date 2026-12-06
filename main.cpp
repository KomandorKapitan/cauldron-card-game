// Cauldron card game simulator.
//
// Builds a deck, shuffles and deals it, then plays a whole round with every
// player using the same simple strategy, and prints the moves and the score.

#include <cstddef>
#include <cstdint>
#include <iostream>
#include <random>
#include <utility>
#include <vector>

// Colour 0 is green: green cards fit every cauldron and cost double.
static const int Green = 0;
static const int MaxColours = 6;
static const char* const ColourNames[MaxColours + 1] = {"green",  "blue",  "red",  "violet",
                                                         "yellow", "white", "black"};

struct Card {
    int value = 0;
    int colour = Green;
};

struct Player {
    std::vector<Card> hand;   // cards still to be played, first card first
    std::vector<Card> taken;  // cards collected from exploded cauldrons
};

struct Cauldron {
    static const int Empty = -1;

    std::vector<Card> cards;

    // The colour of the first non-green card; green while the cauldron holds
    // only green cards.
    int colour() const {
        for (const Card& card : cards) {
            if (card.colour != Green) {
                return card.colour;
            }
        }
        return cards.empty() ? Empty : Green;
    }

    int sum() const {
        int total = 0;
        for (const Card& card : cards) {
            total += card.value;
        }
        return total;
    }
};

struct Game {
    int threshold = 0;
    int colourCount = 0;
    int activePlayer = 0;
    std::vector<Player> players;
    std::vector<Cauldron> cauldrons;
};

static void printCards(const std::vector<Card>& cards) {
    for (const Card& card : cards) {
        std::cout << ' ' << card.value << ' ' << ColourNames[card.colour];
    }
    std::cout << '\n';
}

static void printState(const Game& game) {
    std::cout << "active player = " << game.activePlayer + 1 << '\n';
    std::cout << "players number = " << game.players.size() << '\n';
    std::cout << "explosion threshold = " << game.threshold << '\n';
    for (std::size_t p = 0; p < game.players.size(); p++) {
        std::cout << p + 1 << " player hand cards:";
        printCards(game.players[p].hand);
        std::cout << p + 1 << " player deck cards:";
        printCards(game.players[p].taken);
    }
    for (std::size_t c = 0; c < game.cauldrons.size(); c++) {
        std::cout << c + 1 << " pile cards:";
        printCards(game.cauldrons[c].cards);
    }
}

// Green cards first, then every colour with the same list of values.
static std::vector<Card> buildDeck(int colourCount, int greenCount, int greenValue,
                                   const std::vector<int>& values) {
    std::vector<Card> deck;
    for (int i = 0; i < greenCount; i++) {
        deck.push_back({greenValue, Green});
    }
    for (int colour = 1; colour <= colourCount; colour++) {
        for (int value : values) {
            deck.push_back({value, colour});
        }
    }
    return deck;
}

// Fisher-Yates shuffle with an explicit generator, so a seed gives the same
// deal on every platform.
static void shuffle(std::vector<Card>& deck, std::uint32_t seed) {
    std::mt19937 generator(seed);
    for (std::size_t i = deck.size(); i > 1; i--) {
        std::size_t j = generator() % i;
        std::swap(deck[i - 1], deck[j]);
    }
}

static void deal(const std::vector<Card>& deck, std::vector<Player>& players) {
    for (std::size_t i = 0; i < deck.size(); i++) {
        players[i % players.size()].hand.push_back(deck[i]);
    }
}

// The simple strategy: use the cauldron that already has the card's colour,
// otherwise the first cauldron without a colour of its own. A green card
// that finds no green-only cauldron goes to the first cauldron.
static std::size_t chooseCauldron(const std::vector<Cauldron>& cauldrons, const Card& card) {
    for (std::size_t c = 0; c < cauldrons.size(); c++) {
        if (cauldrons[c].colour() == card.colour) {
            return c;
        }
    }
    if (card.colour != Green) {
        for (std::size_t c = 0; c < cauldrons.size(); c++) {
            int colour = cauldrons[c].colour();
            if (colour == Cauldron::Empty || colour == Green) {
                return c;
            }
        }
    }
    return 0;
}

// The active player plays the first card from the hand. A cauldron whose sum
// goes over the threshold explodes and the player takes all its cards.
static void playMove(Game& game) {
    Player& player = game.players[game.activePlayer];
    Card card = player.hand.front();
    player.hand.erase(player.hand.begin());

    std::size_t index = chooseCauldron(game.cauldrons, card);
    Cauldron& cauldron = game.cauldrons[index];
    cauldron.cards.push_back(card);
    std::cout << "player " << game.activePlayer + 1 << " plays " << card.value << ' '
              << ColourNames[card.colour] << " on pile " << index + 1 << '\n';

    if (cauldron.sum() > game.threshold) {
        std::cout << "pile " << index + 1 << " explodes with " << cauldron.sum() << ": player "
                  << game.activePlayer + 1 << " takes " << cauldron.cards.size() << " cards\n";
        player.taken.insert(player.taken.end(), cauldron.cards.begin(), cauldron.cards.end());
        cauldron.cards.clear();
    }
}

static bool anyCardsInHand(const Game& game) {
    for (const Player& player : game.players) {
        if (!player.hand.empty()) {
            return true;
        }
    }
    return false;
}

// Every taken card costs one point and a green one two. The player holding
// strictly the most cards of a colour is immune to it and pays nothing for it.
static void printResults(const Game& game) {
    std::size_t playerCount = game.players.size();
    std::vector<std::vector<int>> counts(playerCount, std::vector<int>(MaxColours + 1, 0));
    for (std::size_t p = 0; p < playerCount; p++) {
        for (const Card& card : game.players[p].taken) {
            counts[p][card.colour]++;
        }
    }

    std::vector<int> scores(playerCount, 0);
    for (std::size_t p = 0; p < playerCount; p++) {
        scores[p] = 2 * counts[p][Green];
        for (int colour = 1; colour <= game.colourCount; colour++) {
            scores[p] += counts[p][colour];
        }
    }
    for (int colour = 1; colour <= game.colourCount; colour++) {
        std::size_t leader = 0;
        bool unique = true;
        for (std::size_t p = 1; p < playerCount; p++) {
            if (counts[p][colour] > counts[leader][colour]) {
                leader = p;
                unique = true;
            } else if (counts[p][colour] == counts[leader][colour]) {
                unique = false;
            }
        }
        if (unique && counts[leader][colour] > 0) {
            std::cout << "player " << leader + 1 << " is immune to " << ColourNames[colour] << '\n';
            scores[leader] -= counts[leader][colour];
        }
    }

    int best = scores[0];
    for (std::size_t p = 0; p < playerCount; p++) {
        std::cout << "player " << p + 1 << " score = " << scores[p] << '\n';
        if (scores[p] < best) {
            best = scores[p];
        }
    }
    std::cout << "lowest score:";
    for (std::size_t p = 0; p < playerCount; p++) {
        if (scores[p] == best) {
            std::cout << " player " << p + 1;
        }
    }
    std::cout << '\n';
}

int main() {
    int playerCount, colourCount, greenCount, greenValue, valueCount;
    if (!(std::cin >> playerCount >> colourCount >> greenCount >> greenValue >> valueCount) ||
        playerCount < 1 || colourCount < 1 || colourCount > MaxColours || greenCount < 0 ||
        greenValue < 1 || valueCount < 1) {
        std::cerr << "Invalid input: expected players, colours (1-6), green cards, green value, "
                     "values per colour\n";
        return 1;
    }
    std::vector<int> values(valueCount);
    for (int& value : values) {
        if (!(std::cin >> value) || value < 1) {
            std::cerr << "Invalid input: card values must be positive integers\n";
            return 1;
        }
    }
    int threshold;
    std::uint32_t seed;
    if (!(std::cin >> threshold >> seed) || threshold < 1) {
        std::cerr << "Invalid input: expected explosion threshold and shuffle seed\n";
        return 1;
    }

    Game game;
    game.threshold = threshold;
    game.colourCount = colourCount;
    game.players.resize(playerCount);
    game.cauldrons.resize(colourCount);

    std::vector<Card> deck = buildDeck(colourCount, greenCount, greenValue, values);
    shuffle(deck, seed);
    deal(deck, game.players);

    std::cout << "== deal ==\n";
    printState(game);

    std::cout << "== moves ==\n";
    while (anyCardsInHand(game)) {
        if (!game.players[game.activePlayer].hand.empty()) {
            playMove(game);
        }
        game.activePlayer = (game.activePlayer + 1) % playerCount;
    }

    std::cout << "== end of round ==\n";
    printState(game);

    std::cout << "== results ==\n";
    printResults(game);
    return 0;
}
