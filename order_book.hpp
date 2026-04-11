#ifndef ORDER_BOOK_HPP
#define ORDER_BOOK_HPP


#include <iostream>
#include <map>
#include <queue>


enum Type {BUY, SELL};
struct order
{
    double  price;
    Type    type;
    int     quantity;
    long    id;
    order(double p, Type t, int q, long i)
        : price(p), type(t), quantity(q), id(i) {}
};


template <typename MapType>
void print_side(MapType& side)
{
    for (typename MapType:: iterator it = side.begin(); it != side.end(); ++it)
    {
        std::queue<order> tmp = it->second;
        std::cout << "Price: " << it->first << std::endl;
        while (!tmp.empty())
        {
            std::cout << "  ID: " << tmp.front().id
                      << " Quantity: " << tmp.front().quantity << std::endl;
            tmp.pop();
        }
    }
}


class OrderBook
{
    private:
        std::map<double,std::queue<order>, std::greater<double> > bids;
        std::map <double,std::queue<order> > asks;
        long next_id;
    public:
        OrderBook();
        void add_order(double p, Type t, int quantity);
        int match_buy(double p, int q);
        int match_sell(double p ,int q);
        void print();
};



#endif