#include "billing.hpp"

#include <cmath>
#include <iostream>
#include <string>

namespace {

int runTaxTest() {
    const double actual = billing::BillingEngine::applyTax(100.0, 10.0);
    if (std::abs(actual - 110.0) > 1e-6) {
        std::cout << "tests/billing_test.cpp(12): error: Expected 110.0, observed " << actual
                  << "\n";
        std::cout << "[  FAILED  ] BillingTest.TaxRate (1 ms)\n";
        return 1;
    }
    std::cout << "[       OK ] BillingTest.TaxRate (1 ms)\n";
    return 0;
}

int runDiscountTest() {
    const double actual = billing::BillingEngine::calculateTotal(100.0, 15);
    const double expected = 85.0;
    if (std::abs(actual - expected) > 1e-6) {
        std::cout << "tests/billing_test.cpp(24): error: Expected equality of these values: "
                  << "Expected " << expected << ", observed " << actual << "\n";
        std::cout << "#0 0x00401000 in BillingEngine::calculateTotal at src/billing.cpp:12\n";
        std::cout << "[  FAILED  ] BillingTest.DiscountRounding (1 ms)\n";
        return 1;
    }
    std::cout << "[       OK ] BillingTest.DiscountRounding (1 ms)\n";
    return 0;
}

}  // namespace

int main(int argc, char** argv) {
    if (argc > 1 && std::string(argv[1]) == "tax") {
        return runTaxTest();
    }
    if (argc > 1 && std::string(argv[1]) == "discount") {
        return runDiscountTest();
    }
    int rc = 0;
    rc |= runTaxTest();
    rc |= runDiscountTest();
    return rc;
}
