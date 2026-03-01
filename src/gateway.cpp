#include "payment/gateway.hpp"
#include <iostream>
#include <sstream>
#include <iomanip>
#include <ctime>

namespace payment {

// ============================================================================
// CONSTRUCTOR
// ============================================================================

PaymentGateway::PaymentGateway()
    : debug_mode_(false),
      request_counter_(0) {
    
    processor_ = std::make_shared<PaymentProcessor>();
    fraud_detector_ = std::make_shared<FraudDetector>();
    processor_->set_fraud_detector(fraud_detector_);
}

// ============================================================================
// CORE API METHODS
// ============================================================================

PaymentResponse PaymentGateway::process_payment(const PaymentRequest& request) {
    if (debug_mode_) {
        log_request(request);
    }

    // Validate request
    if (!validate_request(request)) {
        return handle_error(ResponseCode::INVALID_REQUEST, "Invalid payment request");
    }

    // Authenticate merchant
    if (!authenticate_merchant(request.merchant_id, request.api_key)) {
        return handle_error(ResponseCode::INVALID_MERCHANT_KEY, 
                           "Invalid merchant credentials");
    }

    try {
        // Create card
        auto card = create_card(request);
        if (!card || !card->is_valid()) {
            return handle_error(ResponseCode::INVALID_CARD, "Card validation failed");
        }

        // Generate transaction ID (idempotency with order_id)
        TransactionId transaction_id = generate_transaction_id();
        if (!request.order_id.empty()) {
            transaction_id = request.order_id;
        }

        // Create transaction
        auto transaction = std::make_shared<Transaction>(
            transaction_id,
            request.merchant_id,
            request.customer_id,
            card,
            request.amount,
            request.currency,
            request.description
        );

        // Add metadata
        for (const auto& pair : request.metadata) {
            transaction->add_metadata(pair.first, pair.second);
        }

        // Process payment
        ResponseMetadata response = processor_->process_payment(transaction, request.customer);

        PaymentResponse payment_response;
        payment_response.success = (response.code == ResponseCode::SUCCESS ||
                                   response.code == ResponseCode::AUTHORIZED ||
                                   response.code == ResponseCode::CAPTURED);
        payment_response.transaction_id = transaction->get_transaction_id();
        payment_response.status = transaction->get_status();
        payment_response.response = response;
        payment_response.message = response.message;

        if (debug_mode_) {
            log_response(payment_response);
        }

        return payment_response;

    } catch (const std::exception& e) {
        if (debug_mode_) {
            std::cerr << "[ERROR] Exception in process_payment: " << e.what() << std::endl;
        }
        return handle_error(ResponseCode::GATEWAY_ERROR, 
                           "Internal gateway error");
    }
}

PaymentResponse PaymentGateway::authorize_payment(const PaymentRequest& request) {
    if (debug_mode_) {
        log_request(request);
    }

    if (!validate_request(request)) {
        return handle_error(ResponseCode::INVALID_REQUEST, "Invalid payment request");
    }

    if (!authenticate_merchant(request.merchant_id, request.api_key)) {
        return handle_error(ResponseCode::INVALID_MERCHANT_KEY,
                           "Invalid merchant credentials");
    }

    try {
        auto card = create_card(request);
        if (!card || !card->is_valid()) {
            return handle_error(ResponseCode::INVALID_CARD, "Card validation failed");
        }

        TransactionId transaction_id = generate_transaction_id();
        auto transaction = std::make_shared<Transaction>(
            transaction_id,
            request.merchant_id,
            request.customer_id,
            card,
            request.amount,
            request.currency,
            request.description
        );

        ResponseMetadata response = processor_->authorize_payment(transaction, request.customer);

        PaymentResponse payment_response;
        payment_response.success = (response.code == ResponseCode::SUCCESS ||
                                   response.code == ResponseCode::AUTHORIZED);
        payment_response.transaction_id = transaction->get_transaction_id();
        payment_response.status = transaction->get_status();
        payment_response.response = response;
        payment_response.message = response.message;

        if (debug_mode_) {
            log_response(payment_response);
        }

        return payment_response;

    } catch (const std::exception& e) {
        if (debug_mode_) {
            std::cerr << "[ERROR] Exception in authorize_payment: " << e.what() << std::endl;
        }
        return handle_error(ResponseCode::GATEWAY_ERROR, "Internal gateway error");
    }
}

PaymentResponse PaymentGateway::capture_payment(const MerchantId& merchant_id,
                                               const TransactionId& transaction_id) {
    if (!authenticate_merchant(merchant_id, "")) {  // Would pass proper API key in production
        return handle_error(ResponseCode::INVALID_MERCHANT_KEY,
                           "Invalid merchant credentials");
    }

    try {
        ResponseMetadata response = processor_->capture_payment(transaction_id);

        PaymentResponse payment_response;
        payment_response.success = (response.code == ResponseCode::SUCCESS);
        payment_response.transaction_id = transaction_id;
        payment_response.response = response;
        payment_response.message = response.message;

        return payment_response;

    } catch (const std::exception& e) {
        if (debug_mode_) {
            std::cerr << "[ERROR] Exception in capture_payment: " << e.what() << std::endl;
        }
        return handle_error(ResponseCode::GATEWAY_ERROR, "Internal gateway error");
    }
}

PaymentResponse PaymentGateway::refund_payment(const MerchantId& merchant_id,
                                              const TransactionId& transaction_id,
                                              Amount refund_amount) {
    if (!authenticate_merchant(merchant_id, "")) {
        return handle_error(ResponseCode::INVALID_MERCHANT_KEY,
                           "Invalid merchant credentials");
    }

    try {
        ResponseMetadata response = processor_->refund_payment(transaction_id, refund_amount);

        PaymentResponse payment_response;
        payment_response.success = (response.code == ResponseCode::SUCCESS);
        payment_response.transaction_id = transaction_id;
        payment_response.response = response;
        payment_response.message = response.message;

        return payment_response;

    } catch (const std::exception& e) {
        if (debug_mode_) {
            std::cerr << "[ERROR] Exception in refund_payment: " << e.what() << std::endl;
        }
        return handle_error(ResponseCode::GATEWAY_ERROR, "Internal gateway error");
    }
}

PaymentResponse PaymentGateway::get_transaction_status(const MerchantId& merchant_id,
                                                      const TransactionId& transaction_id) {
    if (!authenticate_merchant(merchant_id, "")) {
        return handle_error(ResponseCode::INVALID_MERCHANT_KEY,
                           "Invalid merchant credentials");
    }

    try {
        auto transaction = processor_->retrieve_transaction(transaction_id);
        
        if (!transaction) {
            return handle_error(ResponseCode::PROCESSING_ERROR, "Transaction not found");
        }

        PaymentResponse payment_response;
        payment_response.success = true;
        payment_response.transaction_id = transaction->get_transaction_id();
        payment_response.status = transaction->get_status();
        payment_response.response = transaction->get_response();
        payment_response.message = "Transaction retrieved successfully";

        return payment_response;

    } catch (const std::exception& e) {
        if (debug_mode_) {
            std::cerr << "[ERROR] Exception in get_transaction_status: " << e.what() << std::endl;
        }
        return handle_error(ResponseCode::GATEWAY_ERROR, "Internal gateway error");
    }
}

// ============================================================================
// MERCHANT MANAGEMENT
// ============================================================================

void PaymentGateway::register_merchant(const Merchant& merchant) {
    merchants_[merchant.merchant_id] = merchant;
    processor_->register_merchant(merchant);

    if (debug_mode_) {
        std::cout << "[MERCHANT REGISTERED] ID: " << merchant.merchant_id
                  << " Name: " << merchant.name << std::endl;
    }
}

bool PaymentGateway::authenticate_merchant(const MerchantId& merchant_id,
                                          const std::string& api_key) {
    if (merchants_.find(merchant_id) == merchants_.end()) {
        return false;
    }

    const auto& merchant = merchants_[merchant_id];
    return merchant.is_active && (api_key.empty() || merchant.api_key == api_key);
}

// ============================================================================
// CONFIGURATION
// ============================================================================

void PaymentGateway::configure_fraud_detection(std::shared_ptr<FraudDetector> detector) {
    fraud_detector_ = detector;
    processor_->set_fraud_detector(detector);
}

void PaymentGateway::enable_debug_mode(bool enabled) {
    debug_mode_ = enabled;
}

// ============================================================================
// PRIVATE HELPER METHODS
// ============================================================================

PaymentResponse PaymentGateway::handle_error(ResponseCode code,
                                            const std::string& message) {
    PaymentResponse response;
    response.success = false;
    response.response.code = code;
    response.response.message = message;
    response.message = message;
    response.response.timestamp = std::chrono::system_clock::to_time_t(
        std::chrono::system_clock::now());
    return response;
}

std::shared_ptr<Card> PaymentGateway::create_card(const PaymentRequest& request) {
    return std::make_shared<Card>(
        request.card_number,
        request.card_holder_name,
        request.expiry_date,
        request.cvv
    );
}

TransactionId PaymentGateway::generate_transaction_id() {
    std::stringstream ss;
    auto now = std::chrono::system_clock::now();
    auto time = std::chrono::system_clock::to_time_t(now);
    
    ss << "txn_" << std::hex << time << "_" << (request_counter_++);
    return ss.str();
}

bool PaymentGateway::validate_request(const PaymentRequest& request) {
    // Basic validation
    if (request.merchant_id.empty() || 
        request.api_key.empty() ||
        request.customer_id.empty() ||
        request.card_number.empty() ||
        request.card_holder_name.empty() ||
        request.expiry_date.empty() ||
        request.cvv.empty() ||
        request.amount <= 0 ||
        request.customer.email.empty()) {
        return false;
    }

    return true;
}

void PaymentGateway::log_request(const PaymentRequest& request) {
    std::cout << "[REQUEST] Merchant: " << request.merchant_id
              << " Amount: " << request.amount
              << " Currency: " << static_cast<int>(request.currency)
              << " Customer: " << request.customer_id << std::endl;
}

void PaymentGateway::log_response(const PaymentResponse& response) {
    std::cout << "[RESPONSE] TransactionID: " << response.transaction_id
              << " Success: " << (response.success ? "true" : "false")
              << " Status: " << static_cast<int>(response.status)
              << " Message: " << response.message << std::endl;
}

} // namespace payment
