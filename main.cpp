#include <iostream>
#include <string>
#include <future>
#include <chrono>
#include <thread>
#include <syncstream>
#include <iomanip>

using namespace std;
using namespace std::chrono;

void do_task(const string& name, seconds duration)
{
    this_thread::sleep_for(duration);
    osyncstream(cout) << name << '\n';
}

void slow(const string& name)
{
    do_task(name, seconds(7));
}

void quick(const string& name)
{
    do_task(name, seconds(1));
}

void work()
{
    auto start = steady_clock::now();

    promise<void> pA1Done;
    shared_future<void> fA1Done = pA1Done.get_future().share();

    promise<void> pB2Done;
    shared_future<void> fB2Done = pB2Done.get_future().share();

    auto worker = async(launch::async,
        [fA1Done, pB2 = move(pB2Done)]() mutable
        {
            slow("A2");
            fA1Done.get();
            quick("B2");
            pB2.set_value();
            quick("B3");
            quick("D");
        });

    slow("A1");
    pA1Done.set_value();

    quick("B1");
    fB2Done.get();
    quick("C");

    worker.get();

    auto end = steady_clock::now();
    double total = duration_cast<duration<double>>(end - start).count();

    osyncstream out(cout);
    out << fixed << setprecision(3);
    out << "Total time: " << total << " seconds\n";
    out << "Work is done!\n";
}

int main()
{
    work();
    return 0;
}
