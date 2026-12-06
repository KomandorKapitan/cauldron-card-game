# Cauldron card game simulator

Simulates one round of a card game in which players throw cards into
cauldrons and try not to make them explode. The program builds the deck,
shuffles and deals it, plays the whole round with every player using the same
simple strategy, and prints each move and the final score.

## Rules

- The deck has up to six colours (blue, red, violet, yellow, white, black),
  each with the same list of card values, plus a number of green cards that
  all share one value.
- There is one cauldron per colour. A cauldron takes the colour of the first
  non-green card thrown into it and accepts only that colour afterwards.
  Green cards fit every cauldron.
- All cards are dealt. Players take turns throwing one card into a cauldron.
- When the sum of the values in a cauldron goes over the explosion threshold,
  the cauldron explodes: the player who threw the last card takes all its
  cards and the cauldron is empty again.
- The round ends when all cards have been played. Every taken card costs one
  point, a green one two points.
- The player who holds strictly more cards of a colour than anyone else is
  immune to that colour and pays nothing for it. Nobody is immune to green.
- The lowest score wins.

## Strategy

Every player plays the first card in their hand:

1. into the cauldron that already has the card's colour;
2. otherwise into the first cauldron that is empty or holds only green cards;
3. a green card with no green-only cauldron goes into the first cauldron.

## Build

Requires CMake 3.16+ and a C++17 compiler.

```sh
cmake -S . -B build
cmake --build build
```

## Test

```sh
ctest --test-dir build --output-on-failure
```

Each test pipes `tests/<name>.in` into the program and compares the output
with `tests/<name>.expected`.

## Input format

Whitespace-separated integers on standard input.

```
P C G V N        players, colours (1-6), green cards, value of a green card,
                 number of values per colour
v1 ... vN        the values each colour gets
T S              explosion threshold, shuffle seed
```

The same seed always gives the same deal.

## Output

Four sections: the deal, the moves, the state at the end of the round, and
the results. A state lists the cards in each player's hand, the cards each
player has taken (`deck cards`) and the cards in each cauldron (`pile cards`).

## Example

```
3 2 2 4 3
2 5 7
10 42
```

Three players, two colours with the values 2, 5 and 7, two green cards worth
4, explosion threshold 10.

```
== deal ==
active player = 1
players number = 3
explosion threshold = 10
1 player hand cards: 4 green 7 red 2 blue
1 player deck cards:
2 player hand cards: 4 green 2 red 5 red
2 player deck cards:
3 player hand cards: 5 blue 7 blue
3 player deck cards:
1 pile cards:
2 pile cards:
== moves ==
player 1 plays 4 green on pile 1
player 2 plays 4 green on pile 1
player 3 plays 5 blue on pile 1
pile 1 explodes with 13: player 3 takes 3 cards
player 1 plays 7 red on pile 1
player 2 plays 2 red on pile 1
player 3 plays 7 blue on pile 2
player 1 plays 2 blue on pile 2
player 2 plays 5 red on pile 1
pile 1 explodes with 14: player 2 takes 3 cards
== end of round ==
active player = 3
players number = 3
explosion threshold = 10
1 player hand cards:
1 player deck cards:
2 player hand cards:
2 player deck cards: 7 red 2 red 5 red
3 player hand cards:
3 player deck cards: 4 green 4 green 5 blue
1 pile cards:
2 pile cards: 7 blue 2 blue
== results ==
player 3 is immune to blue
player 2 is immune to red
player 1 score = 0
player 2 score = 0
player 3 score = 4
lowest score: player 1 player 2
```
