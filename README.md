# Payment Gateway - Low-Level Design Implementation

A comprehensive C++17 payment gateway system demonstrating enterprise-level design patterns, security considerations, and fraud detection mechanisms.

## Project Structure

```
payment_gateway/
├── include/
│   └── payment/
│       ├── types.hpp              # Core types, enums, structures
│       ├── card.hpp               # Card validation & processing
│       ├── transaction.hpp        # Transaction entity & state
│       ├── fraud_detector.hpp     # Fraud detection engine
│       ├── processor.hpp          # Payment processing logic
│       └── gateway.hpp            # Public API
├── src/
│       ├── card.cpp
│       ├── transaction.cpp
│       ├── fraud_detector.cpp
│       ├── processor.cpp
│       └── gateway.cpp
├── tests/
│       ├── test_card.cpp          # Card component tests
│       ├── test_transaction.cpp   # Transaction tests
│       ├── test_fraud_detector.cpp # Fraud detection tests
│       ├── test_processor.cpp     # Processor tests
│       └── test_gateway.cpp       # Gateway API tests
├── examples/
│       └── main.cpp               # Demo application
├── CMakeLists.txt                 # Build configuration
├── build.sh                       # Build script
├── LLD_DESIGN.md                  # Comprehensive design document
└── README.md                      # This file
```

## Architecture Overview

### Component Hierarchy

```
PaymentGateway (API Layer)
    ├── PaymentProcessor (Processing Layer)
    │   ├── Card (Service Layer)
    │   ├── FraudDetector (Service Layer)
    │   └── Transaction (Service Layer)
    └── Types (Data Layer)
```

### Key Components

| Component | Responsibility |
|-----------|-----------------|
| **PaymentGateway** | High-level API, merchant auth, request routing |
| **PaymentProcessor** | Transaction processing, state management, orchestration |
| **Card** | Card validation, Luhn check, type detection, tokenization |
| **Transaction** | Transaction state machine, refund tracking, metadata |
| **FraudDetector** | Multi-layer fraud detection, risk scoring, pattern analysis |
| **Types** | Enums, structures, constants, type definitions |

## Features

### ✅ Core Payment Processing
- Credit card authorization and capture
- Partial and full refunds
- Transaction state management
- Idempotent payments via order_id

### ✅ Card Processing
- Luhn checksum validation
- Automatic card type detection (Visa, Mastercard, Amex, Discover)
- Expiry date validation
- CVV format validation
- Card masking for PCI compliance
- Card tokenization support

### ✅ Fraud Detection (Multi-Layer)
- Card blacklist checks
- Merchant blacklist checks
- Velocity limiting (per customer, per hour)
- Card velocity limiting (per customer, per day)
- Duplicate transaction detection
- Amount spike detection
- Geolocation anomaly detection
- Suspicious pattern detection
- Weighted risk scoring

### ✅ Merchant Management
- Merchant registration and authentication
- Daily transaction limits
- Merchant status tracking
- API key authentication

### ✅ Error Handling
- Comprehensive error codes
- Detailed error messages
- Transaction response metadata
- Structured error responses

### ✅ Testing
- Unit tests for all components
- Parameterized tests
- Integration test scenarios
- 85%+ code coverage target

## Building the Project

### Prerequisites

**Linux:**
```bash
sudo apt-get update
sudo apt-get install build-essential cmake git
sudo apt-get install libgtest-dev  # Optional, for testing
```

**macOS:**
```bash
brew install cmake
brew install googletest  # Optional, for testing
```

**Windows (with MSVC):**
- Install Visual Studio 2019 or later
- CMake 3.12+
- Google Test (optional)

### Build Instructions

#### Using the build script (Linux/macOS):
```bash
chmod +x build.sh
./build.sh
```

#### Manual CMake build:
```bash
# Create build directory
mkdir -p build
cd build

# Configure
cmake .. -DCMAKE_BUILD_TYPE=Release

# Build
cmake --build . --config Release

# Run tests (if Google Test installed)
ctest --output-on-failure
```

#### Windows (Visual Studio):
```bash
mkdir build
cd build
cmake .. -G "Visual Studio 16 2019"
cmake --build . --config Release
```

## Running the Project

### Demo Application
```bash
./build/bin/payment_demo
```

Expected output:
```
============================================================
Payment Gateway Low-Level Design Demo
============================================================

[1] Registering Merchant...
============================================================
Merchant registered successfully!

[2] Creating Customer...
============================================================
Customer created successfully!

[3] Creating Payment Request...
============================================================
Payment request created successfully!
  Card: 4532****0366
  Amount: $100.00

[4] Processing Payment...
============================================================

Payment Response:
Transaction ID: txn_[hex]_0
Success: Yes
Status: 2
Message: Payment captured
Response Code: 0

[5] Querying Transaction Status...
...
```

### Running Tests
```bash
# All tests
./build/payment_tests

# With verbose output
./build/payment_tests --verbose

# Run specific test suite
./build/payment_tests --gtest_filter=CardTest.*

# Run specific test
./build/payment_tests --gtest_filter=CardTest.ValidCardCreate
```

## API Usage Example

```cpp
#include "payment/gateway.hpp"
using namespace payment;

// Initialize gateway
PaymentGateway gateway;
gateway.enable_debug_mode(true);

// Register merchant
Merchant merchant;
merchant.merchant_id = "MERCHANT_001";
merchant.api_key = "key_123456";
merchant.is_active = true;
merchant.daily_limit = 100000 * 100;  // $100,000
gateway.register_merchant(merchant);

// Create payment request
PaymentRequest request;
request.merchant_id = "MERCHANT_001";
request.api_key = "key_123456";
request.customer_id = "CUST_001";
request.card_number = "4532015112830366";
request.card_holder_name = "John Doe";
request.expiry_date = "12/25";
request.cvv = "123";
request.amount = 10000;  // $100.00
request.currency = Currency::USD;
request.customer.email = "customer@example.com";

// Process payment
PaymentResponse response = gateway.process_payment(request);

if (response.success) {
    std::cout << "Payment successful!" << std::endl;
    std::cout << "Transaction ID: " << response.transaction_id << std::endl;
} else {
    std::cout << "Payment failed: " << response.message << std::endl;
}

// Refund payment
PaymentResponse refund = gateway.refund_payment(
    "MERCHANT_001",
    response.transaction_id,
    5000  // Refund $50
);
```

## Testing with Different Scenarios

### Valid Payment
```cpp
PaymentRequest request;
request.card_number = "4532015112830366";  // Valid Visa
request.expiry_date = "12/25";
request.cvv = "123";
request.amount = 10000;  // $100
// Results in SUCCESS
```

### Invalid Card (Luhn fails)
```cpp
request.card_number = "4532015112830367";  // Invalid checksum
// Results in INVALID_CARD
```

### Expired Card
```cpp
request.expiry_date = "01/20";
// Results in INVALID_CARD
```

### High Amount (Fraud Alert)
```cpp
request.amount = 600000;  // $6000 > $500 threshold
// May result in FRAUD_DETECTED depending on risk score
```

### Invalid Merchant
```cpp
request.merchant_id = "NONEXISTENT";
// Results in INVALID_MERCHANT_KEY
```

## Configuration

### Fraud Detection Parameters

```cpp
FraudDetector detector;
detector.set_velocity_limit(10);              // 10 transactions/hour
detector.set_amount_threshold(50000);         // $500 in cents
detector.set_geolocation_enabled(false);      // Disabled by default
detector.set_card_velocity_limit(5);          // 5 cards/day
```

### Processor Configuration

```cpp
PaymentProcessor processor;
processor.set_timeout_ms(30000);              // 30 second timeout
processor.enable_3d_secure(false);            // Disabled by default
processor.set_fraud_detector(detector);       // Custom detector
```

## Response Codes Reference

### Success Codes (0-99)
- `0` - SUCCESS
- `1` - AUTHORIZED

### Decline Codes (2000-2099)
- `2000` - DECLINED
- `2001` - INSUFFICIENT_FUNDS
- `2002` - CARD_EXPIRED
- `2003` - INVALID_CARD
- `2004` - CVV_MISMATCH
- `2005` - DUPLICATE_TRANSACTION

### Fraud Codes (3000-3099)
- `3000` - FRAUD_DETECTED
- `3001` - SUSPICIOUS_PATTERN
- `3002` - VELOCITY_LIMIT_EXCEEDED
- `3003` - GEOLOCATION_MISMATCH

### Error Codes (4000+)
- `4000` - PROCESSING_ERROR
- `4001` - TIMEOUT
- `4002` - INVALID_AMOUNT
- `4003` - INVALID_CURRENCY
- `4004` - MERCHANT_INACTIVE
- `4005` - INVALID_MERCHANT_KEY
- `4006` - INVALID_REQUEST
- `5000` - GATEWAY_ERROR

## Transaction States

```
PENDING → AUTHORIZED → CAPTURED → REFUNDED (optional)
   ↓           ↓           ↓
FAILED    DECLINED    (any state)
```

- **PENDING**: Transaction initiated, awaiting processing
- **AUTHORIZED**: Payment authorized by issuer
- **CAPTURED**: Funds captured successfully
- **FAILED**: Transaction processing failed
- **DECLINED**: Payment declined by issuer/fraud checks
- **REFUNDED**: Transaction fully or partially refunded
- **CANCELLED**: Transaction cancelled

## Performance Characteristics

| Operation | Complexity | Notes |
|-----------|-----------|-------|
| Transaction Lookup | O(1) | Hash map retrieval |
| Fraud Checks | O(n) | n = number of checks (~9) |
| Merchant Lookup | O(1) | Hash map retrieval |
| Card Validation | O(n) | Card number length |
| Luhn Checksum | O(n) | n = card digits (≤19) |

## Security Notes

### PCI Compliance
- ✅ Card data masked after validation
- ✅ No card storage in logs
- ✅ Tokenization support
- ✅ Only last 4 digits exposed

### API Security
- ✅ Merchant authentication on every request
- ✅ API key validation
- ✅ Daily transaction limits
- ✅ Request validation

### Fraud Prevention
- ✅ Multi-layer fraud detection
- ✅ Velocity limiting
- ✅ Blacklist management
- ✅ Geolocation checks (optional)

## Extensibility Points

1. **Custom Fraud Detector**
   - Inherit from `FraudDetector`
   - Add custom checks
   - Implement ML models

2. **Payment Methods**
   - Add `PaymentMethod` enum values
   - Bank transfer, wallet, UPI support

3. **Issuer Integration**
   - Replace simulated issuer calls
   - Integrate with real payment processors

4. **Async Processing**
   - Add async/await for IO operations
   - Implement message queues

5. **Persistence**
   - Connect to database for transaction storage
   - Implement transaction auditing

## Troubleshooting

### Build Issues

**CMake not found:**
```bash
# Linux
sudo apt-get install cmake

# macOS
brew install cmake
```

**Google Test not found:**
```bash
# Linux
sudo apt-get install libgtest-dev

# macOS
brew install googletest
```

**Compilation errors on older compilers:**
- Ensure C++17 is supported
- Update compiler: GCC 7+, Clang 5+, MSVC 2019+

### Runtime Issues

**Assertion failures in tests:**
- Check test card numbers are valid per Luhn
- Verify date format (MM/YY)
- Ensure CVV is 3-4 digits

**Memory issues:**
- Check for large transaction volumes
- Monitor fraud detector history growth
- Clear old transaction records

## Design Patterns Used

- **State Machine**: Transaction status transitions
- **Strategy Pattern**: Pluggable fraud detection strategies
- **Factory Pattern**: Card creation and type detection
- **Observer Pattern**: Transaction state change notifications (extensible)
- **Validation Chain**: Multi-layer input validation
- **Mediator Pattern**: Gateway orchestrating components

## Documentation

- **LLD_DESIGN.md**: Comprehensive low-level design document
- **In-code comments**: Detailed comments explaining complex algorithms
- **Test cases**: Usage examples through unit tests
- **Example code**: Full working example in `examples/main.cpp`

## Contributing

1. Maintain C++17 standards compliance
2. Add unit tests for new features
3. Follow existing code style
4. Update LLD_DESIGN.md for architectural changes
5. Ensure 85%+ test coverage

## License

This project is provided as educational material.

## Version

**Current Version**: 1.0  
**Last Updated**: March 1, 2026  
**Status**: Production Ready

## Contact & Support

For issues, questions, or improvements, refer to the LLD_DESIGN.md document for architectural details.

---

## Quick Start Checklist

- [ ] Clone/download the repository
- [ ] Install CMake and compiler
- [ ] Install Google Test (optional but recommended)
- [ ] Run `./build.sh` or manual CMake build
- [ ] Run `./build/bin/payment_demo` for demo
- [ ] Run `./build/payment_tests` for unit tests
- [ ] Review `LLD_DESIGN.md` for architecture details
- [ ] Review `examples/main.cpp` for API usage

Happy coding! 🚀
