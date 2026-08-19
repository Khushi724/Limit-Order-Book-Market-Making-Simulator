#include <algorithm>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <random>
#include <vector>

struct Order {
    double price;
    int quantity;
};

class OrderBook {
private:
    std::vector<Order> bids;
    std::vector<Order> asks;

public:

    void add_bid(double price, int quantity) {
        bids.push_back({price, quantity});

        std::sort(
            bids.begin(),
            bids.end(),
            [](const Order& a, const Order& b) {
                return a.price > b.price;
            }
        );
    }

    void add_ask(double price, int quantity) {
        asks.push_back({price, quantity});

        std::sort(
            asks.begin(),
            asks.end(),
            [](const Order& a, const Order& b) {
                return a.price < b.price;
            }
        );
    }

    double best_bid() const {
        return bids.empty()
            ? 0.0
            : bids.front().price;
    }

    double best_ask() const {
        return asks.empty()
            ? 0.0
            : asks.front().price;
    }

    double mid_price() const {
        if (bids.empty() || asks.empty())
            return 0.0;

        return (best_bid() + best_ask()) / 2.0;
    }
};

class MarketMaker {
private:
    int inventory = 0;
    double cash = 0.0;

    double risk_aversion;
    int max_inventory;

public:

    MarketMaker(
        double risk_aversion_,
        int max_inventory_
    )
        : risk_aversion(risk_aversion_),
          max_inventory(max_inventory_) {}

    void quote(double mid, double spread) {

        double reservation_price =
            mid - risk_aversion * inventory;

        double bid =
            reservation_price - spread / 2.0;

        double ask =
            reservation_price + spread / 2.0;

        std::cout
            << "Inventory: "
            << inventory
            << " | Bid: "
            << bid
            << " | Ask: "
            << ask
            << "\n";
    }

    void buy(double price, int quantity) {

        if (inventory + quantity <= max_inventory) {
            inventory += quantity;
            cash -= price * quantity;
        }
    }

    void sell(double price, int quantity) {

        if (inventory - quantity >= -max_inventory) {
            inventory -= quantity;
            cash += price * quantity;
        }
    }

    double mark_to_market(double price) const {
        return cash + inventory * price;
    }

    int get_inventory() const {
        return inventory;
    }
};

int main() {

    std::mt19937 rng(42);

    std::normal_distribution<double>
        price_noise(0.0, 0.05);

    std::uniform_real_distribution<double>
        fill_probability(0.0, 1.0);

    OrderBook book;

    MarketMaker mm(
        0.02,   // inventory risk
        100     // max inventory
    );

    double mid = 100.0;

    double spread = 0.10;

    for (int t = 0; t < 1000; ++t) {

        // Simulate price evolution.
        mid += price_noise(rng);

        double bid = mid - spread / 2.0;
        double ask = mid + spread / 2.0;

        book.add_bid(bid, 10);
        book.add_ask(ask, 10);

        // Random market-order arrivals.
        double p = fill_probability(rng);

        if (p < 0.25) {

            // Someone buys from our ask.
            mm.sell(ask, 1);

        } else if (p > 0.75) {

            // Someone sells into our bid.
            mm.buy(bid, 1);
        }

        if (t % 100 == 0) {

            std::cout
                << "t=" << t
                << " mid=" << mid
                << " inventory="
                << mm.get_inventory()
                << " pnl="
                << mm.mark_to_market(mid)
                << "\n";
        }
    }

    std::cout
        << "\nFinal PnL: "
        << mm.mark_to_market(mid)
        << "\n";

    return 0;
}