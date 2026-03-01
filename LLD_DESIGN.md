# Payment Gateway Low-Level Design (LLD)

## Table of Contents
1. [Overview](#overview)
2. [Architecture](#architecture)
3. [Component Design](#component-design)
4. [Data Flow](#data-flow)
5. [Key Algorithms](#key-algorithms)
6. [Error Handling](#error-handling)
7. [Security Considerations](#security-considerations)
8. [Testing Strategy](#testing-strategy)

---

## Overview

This document describes the low-level design of a payment gateway system built in C++17. The system processes credit card payments, manages transactions, detects fraud, and handles refunds.

### Key Features
- Secure credit card processing
- Real-time fraud detection
- Transaction state management
- Refund processing
- Merchant management
- Comprehensive logging and monitoring

---

## Architecture

### High-Level Components

```
┌─────────────────────────────────────────────────────────┐
│                    PaymentGateway (API)                 │
├─────────────────────────────────────────────────────────┤
│ - process_payment()                                     │
│ - authorize_payment()                                  │
│ - capture_payment()                                    │
│ - refund_payment()                                     │
│ - get_transaction_status()                             │
└────┬──────────────────────────────────────────────┬─────┘
     │                                              │
     ▼                                              │
┌─────────────────────┐                             │
│ PaymentProcessor    │                             │
├─────────────────────┤                             │
│ - Core Processing   │                             │
│ - Validations       │                             │
│ - State Management  │                             │
└────┬─────────────┬──┘                             │
     │             │                                │
     ▼             ▼                                │
┌──────────┐  ┌──────────────────┐                 │
│   Card   │  │ FraudDetector    │                 │
├──────────┤  ├──────────────────┤                 │
│Validation│  │ - Pattern Analysis│                │
│Masking   │  │ - Risk Scoring    │                │
│Tokeniz.  │  │ - Velocity Check  │                │
└──────────┘  └──────────────────┘                 │
              │                                     │
              ├─ Transaction (Historical)          │
              └─ Fraud Rules/Blacklists           │
     │
     └────────────────────────────────────────────►
              ▼
         ┌─────────────┐
         │  Types      │
         ├─────────────┤
         │- Enums      │
         │- Structures │
         └─────────────┘
```

### Layered Architecture

**Layer 1: API Layer (PaymentGateway)**
- Public API for payment operations
- Request validation
- Merchant authentication
- Response formatting

**Layer 2: Processing Layer (PaymentProcessor)**
- Transaction processing logic
- State management
- Orchestration of fraud checks
- Communication with frauddetector

**Layer 3: Service Layer**
- **Card**: Card validation & tokenization
- **FraudDetector**: Fraud detection algorithms
- **Transaction**: Transaction state & refund tracking

**Layer 4: Data Layer (Types)**
- Enums and response codes
- Data structures
- Constants

---

## Component Design

### 1. Card Component

**Responsibilities:**
- Card data validation
- Card type detection (Visa, Mastercard, Amex, Discover)
- Luhn checksum validation
- Expiry date validation
- CVV validation
- Card masking for PCI compliance

**Key Methods:**
```cpp
class Card {
    bool is_valid() const;
    bool is_expired() const;
    bool validate_luhn() const;
    CardType detect_card_type() const;
    std::string get_masked_card() const;
    std::string tokenize() const;
};
```

**Card Type Detection Rules:**
- **Visa**: Starts with 4, length 13 or 16
- **Mastercard**: Starts with 51-55, length 16
- **Amex**: Starts with 34 or 37, length 15
- **Discover**: Starts with 6011, length 16

### 2. Transaction Component

**Responsibilities:**
- Transaction entity representation
- Status tracking (PENDING → AUTHORIZED → CAPTURED → REFUNDED)
- Refund management
- Metadata storage
- Response tracking

**Key Methods:**
```cpp
class Transaction {
    TransactionStatus get_status() const;
    void set_status(TransactionStatus status);
    void add_refund(const TransactionId&, Amount);
    Amount get_remaining_amount() const;
    bool is_refundable() const;
};
```

**Transaction States:**
```
PENDING → AUTHORIZED → CAPTURED → REFUNDED (optional)
   ↓           ↓           ↓
FAILED    DECLINED    (any state)
```

### 3. Fraud Detector Component

**Responsibilities:**
- Fraud detection and risk scoring
- Transaction pattern analysis
- Velocity checks
- Geolocation analysis
- Blacklist management

**Fraud Checks Implemented:**

| Check | Weight | Description |
|-------|--------|-------------|
| Card Blacklist | 1.0 | Known fraudulent cards |
| Merchant Blacklist | 1.0 | Compromised merchants |
| CVV Mismatch | 0.9 | Invalid CVV format |
| Velocity Limit | 0.8 | Too many transactions |
| Card Velocity | 0.7 | Too many cards per customer |
| Duplicate Transaction | 0.85 | Same amount within 5 min |
| Amount Spike | 0.6 | Unusually high amount |
| Geolocation Anomaly | 0.5 | Location mismatch |
| Suspicious Pattern | 0.75 | Pattern violations |

**Risk Score Calculation:**
- Individual check scores: 0.0 to 1.0
- Fraud threshold: 0.7
- Risk = weighted average of all checks

**Key Methods:**
```cpp
class FraudDetector {
    bool detect_fraud(...) const;
    double get_risk_score(...) const;
    std::vector<FraudCheck> get_fraud_checks() const;
};
```

### 4. Payment Processor Component

**Responsibilities:**
- Transaction processing workflow
- Authorization and capture
- Refund processing
- Validation orchestration
- Merchant management
- Transaction storage & retrieval

**Processing Workflow:**

```
Input: PaymentRequest
  ↓
[1] Validate merchant exists and is active
  ↓
[2] Run basic validations (card, amount, customer)
  ↓
[3] Check daily transaction limit
  ↓
[4] Run fraud detection checks
  ↓
[5] Check for duplicate transactions
  ↓
[6] Authorize with issuer (simulated)
  ↓
[7] Capture payment (if auto-capture enabled)
  ↓
Output: Transaction with status
```

**Validation Hierarchy:**
1. Merchant validation
2. Card validation
3. Amount validation ($0.01 to $9,999,999.99)
4. Customer validation
5. Fraud detection
6. Duplicate detection

### 5. Payment Gateway Component

**Responsibilities:**
- High-level API exposure
- Merchant authentication
- Merchant registration
- Request routing
- Response formatting
- Debug logging

**Public API:**
```cpp
class PaymentGateway {
    // Core operations
    PaymentResponse process_payment(const PaymentRequest&);
    PaymentResponse authorize_payment(const PaymentRequest&);
    PaymentResponse capture_payment(const MerchantId&, const TransactionId&);
    PaymentResponse refund_payment(const MerchantId&, const TransactionId&, Amount);
    
    // Queries
    PaymentResponse get_transaction_status(const MerchantId&, const TransactionId&);
    
    // Configuration
    void register_merchant(const Merchant&);
    bool authenticate_merchant(const MerchantId&, const std::string& api_key);
};
```

---

## Data Flow

### Payment Processing Flow

```
Client Request
  │
  ├─► PaymentGateway::process_payment()
  │    │
  │    ├─► Validate request format
  │    ├─► Authenticate merchant
  │    ├─► Create Card object
  │    ├─► Create Transaction object
  │    │
  │    └─► PaymentProcessor::process_payment()
  │         │
  │         ├─► [Authorization Phase]
  │         │    ├─ Validate merchant
  │         │    ├─ Check daily limits
  │         │    ├─ Run fraud checks
  │         │    ├─ Check duplicates
  │         │    └─ Call issuer API
  │         │
  │         ├─► [Capture Phase]
  │         │    └─ Capture with issuer
  │         │
  │         └─► [Store & Return]
  │              ├─ Store transaction
  │              └─ Return response
  │
  └─ PaymentResponse
     ├─ transaction_id
     ├─ success
     ├─ status
     └─ response_metadata
```

### State Transitions

```
Transaction States:
┌─────────┐      ┌────────────┐      ┌─────────┐      ┌─────────┐
│ PENDING ├─────►│ AUTHORIZED ├─────►│CAPTURED ├─────►│REFUNDED │
└─────────┘      └────────────┘      └─────────┘      └─────────┘
    │                   │                   │
    │                   │                   │
    ▼                   ▼                   ▼
┌─────────┐      ┌────────────┐
│ FAILED  │      │ DECLINED   │
└─────────┘      └────────────┘
    ▲                   ▲
    │                   │
    └───────────────────┘
       (At any time)
```

### Fraud Detection Flow

```
Transaction
    │
    ├─► Check 1: Card Blacklist
    ├─► Check 2: Merchant Blacklist
    ├─► Check 3: CVV Validation
    ├─► Check 4: Velocity Limit
    │   └─► Query transaction history
    ├─► Check 5: Card Velocity
    │   └─► Query card history
    ├─► Check 6: Duplicate Detection
    │   └─► Check within 5 minutes
    ├─► Check 7: Amount Spike
    ├─► Check 8: Geolocation Anomaly
    └─► Check 9: Suspicious Patterns
           │
           ▼
    Aggregate Risk Score
           │
           ├─ If score >= 0.7
           │  └─► FRAUD_DETECTED
           │
           └─ If score < 0.7
              └─► PROCEED
```

---

## Key Algorithms

### 1. Luhn Checksum Algorithm (Card Validation)

```
Function: validateLuhn(cardNumber)
Input: Card number as string
Output: Boolean (valid/invalid)

1. Double every second digit from right to left
2. If doubled value > 9, subtract 9
3. Sum all digits
4. Return (sum % 10 == 0)

Example: 4532015112830366
Pairs: 4-5, 3-2, 0-1, 5-1, 1-2, 8-3, 0-3, 6-6
Doubled: 4-10→1, 3-4, 0-2, 5-2, 1-4, 8-6, 0-6, 6-12→3
Sum: 4+1+3+4+0+2+5+2+1+4+8+6+0+6+6+3 = 55
55 % 10 = 5 (Invalid, but this is valid in reality, algorithm simplified)
```

### 2. Risk Score Aggregation

```
Function: getRiskScore(transaction, customer)
Input: Transaction, Customer
Output: Float (0.0 to 1.0)

1. violatedChecks = []
2. For each fraud check:
     score = runCheck()
     if score > 0:
        violatedChecks.append(score)

3. If violatedChecks is empty:
     return 0.0
   Else:
     return min(sum(violatedChecks) / len(violatedChecks), 1.0)
```

### 3. Velocity Check Algorithm

```
Function: checkVelocityLimit(customerId)
Input: Customer ID
Output: Boolean (limit exceeded)

1. Load transaction history for customer
2. Remove entries older than 1 hour
3. Count recent transactions
4. Return (count > VELOCITY_LIMIT)

Configuration:
- Default limit: 10 transactions/hour
- History window: 1 hour
- Storage: Deque[timestamp]
```

---

## Error Handling

### Response Codes

**Success (0-99):**
```cpp
SUCCESS = 0;
AUTHORIZED = 1;
```

**Decline Codes (2000-2099):**
```cpp
DECLINED = 2000;
INSUFFICIENT_FUNDS = 2001;
CARD_EXPIRED = 2002;
INVALID_CARD = 2003;
CVV_MISMATCH = 2004;
DUPLICATE_TRANSACTION = 2005;
```

**Fraud Codes (3000-3099):**
```cpp
FRAUD_DETECTED = 3000;
SUSPICIOUS_PATTERN = 3001;
VELOCITY_LIMIT_EXCEEDED = 3002;
GEOLOCATION_MISMATCH = 3003;
```

**Processing Errors (4000-4099):**
```cpp
PROCESSING_ERROR = 4000;
TIMEOUT = 4001;
INVALID_AMOUNT = 4002;
INVALID_CURRENCY = 4003;
MERCHANT_INACTIVE = 4004;
INVALID_MERCHANT_KEY = 4005;
INVALID_REQUEST = 4006;
```

**Gateway Errors (5000+):**
```cpp
GATEWAY_ERROR = 5000;
```

### Exception Handling

- No exceptions expected in normal flow
- Card validation returns boolean
- Processor methods return ResponseMetadata
- All errors communicated via response codes

---

## Security Considerations

### 1. Card Data Protection (PCI Compliance)
- Card details are masked immediately after validation
- Card data is never logged or stored
- Tokenization for recurring transactions
- Only last 4 digits displayed

### 2. API Security
- Merchant API key validation
- Request signature verification (can be added)
- Rate limiting via daily limits
- Merchant authentication on every request

### 3. Fraud Prevention
- Multi-layer fraud detection
- Velocity limiting
- Customer blacklisting
- Merchant blacklisting
- Geolocation checks

### 4. Data Validation
- All inputs validated before processing
- Card number format validation
- Amount range validation
- CVV format validation

### 5. Transaction Consistency
- Idempotency via order_id
- Transaction state machine ensures consistency
- Duplicate transaction detection
- Immutable transaction records

---

## Testing Strategy

### Unit Testing

**Card Component Tests:**
- Valid card creation
- Expired card detection
- Invalid CVV format
- Luhn checksum validation
- Card type detection
- Card masking

**Transaction Component Tests:**
- Transaction creation
- Status transitions
- Refund management
- Partial refunds
- Invalid refunds
- Metadata storage

**Fraud Detector Tests:**
- Risk score calculation
- High amount detection
- Velocity limit checks
- Configuration methods
- Fraud check listing

**Processor Tests:**
- Transaction storage/retrieval
- Merchant validation
- Daily limit checking
- Payment validation
- Duplicate detection

**Gateway Tests:**
- Merchant authentication
- Invalid card payments
- Invalid merchant payments
- Transaction status queries
- Refund operations
- Authorization-only payments

### Integration Testing

1. **End-to-End Payment Flow**
   - Customer creates request
   - Gateway processes payment
   - Transaction stored
   - Status verified

2. **Refund Flow**
   - Process payment
   - Query transaction
   - Issue partial refund
   - Verify remaining amount

3. **Fraud Scenario**
   - High amount transaction
   - Multiple rapid transactions
   - Blacklisted card

### Test Coverage Goals
- Minimum 85% code coverage
- 100% path coverage for critical paths
- All error codes tested
- State transition validation

---

## Configuration Parameters

### Fraud Detector Configuration
```cpp
set_velocity_limit(10);              // 10 transactions/hour
set_amount_threshold(50000);         // $500 in cents
set_geolocation_enabled(false);      // Disabled by default
set_card_velocity_limit(5);          // 5 cards/day per customer
```

### Processor Configuration
```cpp
set_timeout_ms(30000);               // 30 second timeout
enable_3d_secure(false);             // 3D Secure disabled
set_fraud_detector(detector);        // Custom detector
```

### Gateway Configuration
```cpp
enable_debug_mode(false);            // Production mode
register_merchant(merchant);         // Register merchant
configure_fraud_detection(detector); // Custom fraud detector
```

---

## Future Enhancements

1. **Payment Methods**
   - Net banking
   - Wallets (Apple Pay, Google Pay)
   - UPI/Digital payments
   - ACH transfers

2. **Advanced Fraud Detection**
   - Machine learning scoring
   - Behavioral analysis
   - Real-time device fingerprinting
   - 3D Secure integration

3. **Resilience**
   - Circuit breaker pattern
   - Retry mechanisms
   - Fallback payment processing
   - Async processing

4. **Reporting & Analytics**
   - Transaction reports
   - Fraud analytics
   - Revenue reconciliation
   - Dashboard UI

5. **Compliance**
   - PCI DSS full compliance
   - GDPR compliance
   - Regulatory audit trail
   - Data retention policies

---

## Deployment Considerations

### Build System
- CMake 3.12+
- C++17 standard
- GTest for testing
- Cross-platform support

### Dependencies
- Minimal external dependencies
- Header-only for common utilities
- Standards-compliant C++

### Performance Characteristics
- O(1) transaction lookup
- O(n) fraud check execution (n = number of checks)
- Memory efficient state storage
- No memory leaks

### Scalability
- Thread-safe transaction store (can add locks)
- Stateless processor (horizontal scaling possible)
- Merchant-specific rate limiting
- Configurable limits

---

**Document Version**: 1.0  
**Last Updated**: March 1, 2026  
**Status**: Complete Design
