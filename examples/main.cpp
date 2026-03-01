#include "payment/gateway.hpp"
#include <iostream>
#include <iomanip>

using namespace payment;

void print_separator() {
    std::cout << std::string(60, '=') << std::endl;
}

void print_response(const PaymentResponse& response) {
    std::cout << "Transaction ID: " << response.transaction_id << std::endl;
    std::cout << "Success: " << (response.success ? "Yes" : "No") << std::endl;
    std::cout << "Status: " << static_cast<int>(response.status) << std::endl;
    std::cout << "Message: " << response.message << std::endl;
    std::cout << "Response Code: " << static_cast<int>(response.response.code) << std::endl;
}

int main() {
    print_separator();
    std::cout << "Payment Gateway Low-Level Design Demo" << std::endl;
    print_separator();

    // Initialize gateway
    PaymentGateway gateway;
    gateway.enable_debug_mode(true);

    // Register a merchant
    std::cout << "\n[1] Registering Merchant..." << std::endl;
    print_separator();
    
    Merchant merchant;
    merchant.merchant_id = "MERCHANT_001";
    merchant.name = "Online Store Inc.";
    merchant.api_key = "key_123456";
    merchant.is_active = true;
    merchant.daily_limit = 100000 * 100;  // $100,000 in cents
    merchant.daily_processed = 0;
    
    gateway.register_merchant(merchant);
    std::cout << "Merchant registered successfully!" << std::endl;

    // Create customer
    std::cout << "\n[2] Creating Customer..." << std::endl;
    print_separator();
    
    Customer customer;
    customer.customer_id = "CUST_001";
    customer.email = "customer@example.com";
    customer.phone = "1234567890";
    customer.billing_address = {
        "123 Main St",
        "New York",
        "NY",
        "10001",
        "USA"
    };
    
    std::cout << "Customer created successfully!" << std::endl;

    // Create a payment request
    std::cout << "\n[3] Creating Payment Request..." << std::endl;
    print_separator();
    
    PaymentRequest payment_request;
    payment_request.merchant_id = "MERCHANT_001";
    payment_request.api_key = "key_123456";
    payment_request.customer_id = "CUST_001";
    payment_request.customer = customer;
    
    // Card details (test card number)
    payment_request.card_number = "4532015112830366";  // Valid test Visa card
    payment_request.card_holder_name = "John Doe";
    payment_request.expiry_date = "12/25";
    payment_request.cvv = "123";
    
    payment_request.amount = 10000;  // $100.00
    payment_request.currency = Currency::USD;
    payment_request.description = "Purchase of goods";
    payment_request.order_id = "ORDER_001";
    
    payment_request.metadata["source"] = "web";
    payment_request.metadata["ip_address"] = "192.168.1.1";
    
    std::cout << "Payment request created successfully!" << std::endl;
    std::cout << "  Card: " << payment_request.card_number.substr(0, 4) << "****"
              << payment_request.card_number.substr(12) << std::endl;
    std::cout << "  Amount: $" << static_cast<double>(payment_request.amount) / 100.0 << std::endl;

    // Process payment (authorize + capture)
    std::cout << "\n[4] Processing Payment..." << std::endl;
    print_separator();
    
    PaymentResponse payment_response = gateway.process_payment(payment_request);
    
    std::cout << "\nPayment Response:" << std::endl;
    print_response(payment_response);

    // Query transaction status
    std::cout << "\n[5] Querying Transaction Status..." << std::endl;
    print_separator();
    
    PaymentResponse status_response = gateway.get_transaction_status(
        "MERCHANT_001",
        payment_response.transaction_id
    );
    
    std::cout << "Transaction Status:" << std::endl;
    print_response(status_response);

    // Test refund (if captured)
    if (payment_response.success) {
        std::cout << "\n[6] Processing Refund..." << std::endl;
        print_separator();
        
        Amount refund_amount = 5000;  // Refund $50
        PaymentResponse refund_response = gateway.refund_payment(
            "MERCHANT_001",
            payment_response.transaction_id,
            refund_amount
        );
        
        std::cout << "Refund Response:" << std::endl;
        print_response(refund_response);
    }

    // Test with invalid card
    std::cout << "\n[7] Testing with Invalid Card (Declined)..." << std::endl;
    print_separator();
    
    PaymentRequest invalid_request = payment_request;
    invalid_request.card_number = "4532015112830367";  // Invalid card (wrong checksum)
    invalid_request.order_id = "ORDER_002";
    
    PaymentResponse invalid_response = gateway.process_payment(invalid_request);
    
    std::cout << "Invalid Card Response:" << std::endl;
    print_response(invalid_response);

    // Test with high amount (fraud detection)
    std::cout << "\n[8] Testing High Amount (Fraud Detection)..." << std::endl;
    print_separator();
    
    PaymentRequest fraud_request = payment_request;
    fraud_request.amount = 600000;  // $6000 - triggers fraud check
    fraud_request.order_id = "ORDER_003";
    
    PaymentResponse fraud_response = gateway.process_payment(fraud_request);
    
    std::cout << "High Amount Response:" << std::endl;
    print_response(fraud_response);

    print_separator();
    std::cout << "Demo completed successfully!" << std::endl;
    print_separator();

    return 0;
}
