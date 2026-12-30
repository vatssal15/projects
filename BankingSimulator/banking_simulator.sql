CREATE DATABASE IF NOT EXISTS banking_simulator;
USE banking_simulator;

CREATE TABLE IF NOT EXISTS users (
    user_id INT AUTO_INCREMENT PRIMARY KEY,
    username VARCHAR(50) NOT NULL UNIQUE,
    password_hash VARCHAR(255) NOT NULL,
    role ENUM('ADMIN', 'CUSTOMER') NOT NULL DEFAULT 'CUSTOMER'
);

CREATE TABLE IF NOT EXISTS customers (
    customer_id INT AUTO_INCREMENT PRIMARY KEY,
    name VARCHAR(100) NOT NULL,
    mobile VARCHAR(15) NOT NULL,
    email VARCHAR(100) NOT NULL,
    address VARCHAR(200) NOT NULL,
    dob VARCHAR(15) NOT NULL,
    reg_date VARCHAR(15) NOT NULL
);

CREATE TABLE IF NOT EXISTS accounts (
    account_no INT AUTO_INCREMENT PRIMARY KEY,
    customer_id INT NOT NULL,
    account_type VARCHAR(20) NOT NULL,
    balance DOUBLE NOT NULL DEFAULT 0.0,
    status VARCHAR(20) NOT NULL DEFAULT 'ACTIVE',
    FOREIGN KEY (customer_id) REFERENCES customers(customer_id)
) AUTO_INCREMENT = 1001001;

CREATE TABLE IF NOT EXISTS transactions (
    transaction_id INT AUTO_INCREMENT PRIMARY KEY,
    account_no INT NOT NULL,
    transaction_type VARCHAR(20) NOT NULL,
    amount DOUBLE NOT NULL,
    balance_after DOUBLE NOT NULL,
    tx_date VARCHAR(20) NOT NULL,
    FOREIGN KEY (account_no) REFERENCES accounts(account_no)
);

CREATE TABLE IF NOT EXISTS transfers (
    transfer_id INT AUTO_INCREMENT PRIMARY KEY,
    from_account INT NOT NULL,
    to_account INT NOT NULL,
    amount DOUBLE NOT NULL,
    tx_date VARCHAR(20) NOT NULL,
    FOREIGN KEY (from_account) REFERENCES accounts(account_no),
    FOREIGN KEY (to_account) REFERENCES accounts(account_no)
);

CREATE TABLE IF NOT EXISTS loans (
    loan_id INT AUTO_INCREMENT PRIMARY KEY,
    customer_id INT NOT NULL,
    principal DOUBLE NOT NULL,
    interest_rate DOUBLE NOT NULL,
    duration_months INT NOT NULL,
    emi DOUBLE NOT NULL,
    FOREIGN KEY (customer_id) REFERENCES customers(customer_id)
);

CREATE TABLE IF NOT EXISTS loan_payments (
    payment_id INT AUTO_INCREMENT PRIMARY KEY,
    loan_id INT NOT NULL,
    amount DOUBLE NOT NULL,
    payment_date VARCHAR(20) NOT NULL,
    FOREIGN KEY (loan_id) REFERENCES loans(loan_id)
);

SHOW TABLES;

DESCRIBE accounts;

SHOW CREATE TABLE accounts;

DESCRIBE customers;

SHOW CREATE TABLE customers;

SELECT * FROM customers;

SELECT * FROM accounts;

SELECT * FROM loan_payments;