#ifndef PAYMENT_TYPES_HPP
#define PAYMENT_TYPES_HPP

#include <string>
#include <cstdint>
#include <map>

namespace payment {

// ============================================================================
// ENUMERATIONS
// ============================================================================

enum class TransactionStatus {
    PENDING,      // Transaction initiated, awaiting processing
    AUTHORIZED,   // Payment authorized successfully
    CAPTURED,     // Funds captured
    FAILED,       // Transaction failed
    DECLINED,     // Payment declined
    REFUNDED,     // Transaction refunded
    CANCELLED     // Transaction cancelled
};

enum class PaymentMethod {
    CREDIT_CARD,
    DEBIT_CARD,
    NET_BANKING,
    WALLET,
    UPI
};

enum class CardType {
    VISA,
    MASTERCARD,
    AMEX,
    DISCOVER,
    UNKNOWN
};

enum class ResponseCode {
    // Success codes
    SUCCESS = 0,
    AUTHORIZED = 1,
    
    // Decline codes
    DECLINED = 2000,
    INSUFFICIENT_FUNDS = 2001,
    CARD_EXPIRED = 2002,
    INVALID_CARD = 2003,
    CVV_MISMATCH = 2004,
    DUPLICATE_TRANSACTION = 2005,
    
    // Fraud codes
    FRAUD_DETECTED = 3000,
    SUSPICIOUS_PATTERN = 3001,
    VELOCITY_LIMIT_EXCEEDED = 3002,
    GEOLOCATION_MISMATCH = 3003,
    
    // Processing errors
    PROCESSING_ERROR = 4000,
    TIMEOUT = 4001,
    INVALID_AMOUNT = 4002,
    INVALID_CURRENCY = 4003,
    MERCHANT_INACTIVE = 4004,
    INVALID_MERCHANT_KEY = 4005,
    INVALID_REQUEST = 4006,
    GATEWAY_ERROR = 5000
};

enum class Currency {
    USD,  // US Dollar
    EUR,  // Euro
    GBP,  // British Pound
    INR,  // Indian Rupee
    JPY   // Japanese Yen
};

// ============================================================================
// TYPES & CONSTANTS
// ============================================================================

using TransactionId = std::string;
using MerchantId = std::string;
using CustomerId = std::string;
using Amount = int64_t;  // In smallest currency unit (cents/paise)

// ============================================================================
// STRUCTURES
// ============================================================================

struct Address {
    std::string street;
    std::string city;
    std::string state;
    std::string postal_code;
    std::string country;
};

struct Merchant {
    MerchantId merchant_id;
    std::string name;
    std::string api_key;
    bool is_active;
    int64_t daily_limit;      // In smallest currency unit
    int64_t daily_processed;  // Amount processed today
};

struct Customer {
    CustomerId customer_id;
    std::string email;
    std::string phone;
    Address billing_address;
};

// Response metadata
struct ResponseMetadata {
    ResponseCode code;
    std::string message;
    std::string error_details;
    int64_t timestamp;
    std::string reference_id;
};

} // namespace payment

#endif // PAYMENT_TYPES_HPP
