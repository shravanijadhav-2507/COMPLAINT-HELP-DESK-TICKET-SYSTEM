-- Group 7: Complaint / Help-desk Ticket System
-- WARNING: Re-running this script drops and recreates helpdesk_db, erasing existing data.

DROP DATABASE IF EXISTS helpdesk_db;
CREATE DATABASE helpdesk_db;
USE helpdesk_db;

CREATE TABLE staff (
    staff_id INT PRIMARY KEY,
    name VARCHAR(50) NOT NULL
);

CREATE TABLE tickets (
    ticket_id INT AUTO_INCREMENT PRIMARY KEY,
    customer_name VARCHAR(50) NOT NULL,
    problem VARCHAR(200) NOT NULL,
    priority VARCHAR(6) NOT NULL,              -- URGENT or NORMAL
    status VARCHAR(8) NOT NULL DEFAULT 'OPEN', -- OPEN, ASSIGNED or CLOSED
    staff_id INT,
    created_at BIGINT NOT NULL,                -- time(NULL)
    closed_at BIGINT,                          -- NULL until closed
    FOREIGN KEY (staff_id) REFERENCES staff(staff_id)
);

CREATE TABLE comments (
    comment_id INT AUTO_INCREMENT PRIMARY KEY,
    ticket_id INT NOT NULL,
    text VARCHAR(200) NOT NULL,
    created_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
    FOREIGN KEY (ticket_id) REFERENCES tickets(ticket_id)
);

-- Sample staff (5 rows)
INSERT INTO staff (staff_id, name) VALUES
    (1, 'Anjali Nair'),
    (2, 'Rohit Kulkarni'),
    (3, 'Meera Joshi'),
    (4, 'Sanjay Patil'),
    (5, 'Divya Menon');

-- Sample tickets (8 rows; AUTO_INCREMENT continues from 9)
INSERT INTO tickets (ticket_id, customer_name, problem, priority, status, staff_id, created_at, closed_at) VALUES
    (1, 'Rahul Sharma', 'Cannot log in to online banking',       'NORMAL', 'CLOSED',   1,    1767225600, 1767229200),
    (2, 'Priya Singh',  'Payment deducted, order not confirmed', 'URGENT', 'CLOSED',   2,    1767226200, 1767227100),
    (3, 'Amit Verma',   'Refund not received after 10 days',     'NORMAL', 'ASSIGNED', 3,    1767312000, NULL),
    (4, 'Neha Gupta',   'App crashes on startup',                'URGENT', 'ASSIGNED', 1,    1767313800, NULL),
    (5, 'Karan Mehta',  'Invoice shows wrong billing address',   'NORMAL', 'OPEN',     NULL, 1767315600, NULL),
    (6, 'Sneha Iyer',   'Account locked after failed attempts',  'URGENT', 'OPEN',     NULL, 1767316200, NULL),
    (7, 'Vikram Rao',   'Update registered mobile number',       'NORMAL', 'OPEN',     NULL, 1767317400, NULL),
    (8, 'Anita Desai',  'Duplicate charge on card statement',    'URGENT', 'OPEN',     NULL, 1767318000, NULL);

-- Sample comments (6 rows)
INSERT INTO comments (comment_id, ticket_id, text, created_at) VALUES
    (1, 1, 'Customer identity verified by phone.',          '2026-01-01 00:20:00'),
    (2, 1, 'Password reset link sent to registered email.', '2026-01-01 00:40:00'),
    (3, 2, 'Payment gateway confirmed a double debit.',     '2026-01-01 00:12:00'),
    (4, 3, 'Refund request forwarded to the accounts team.','2026-01-02 00:30:00'),
    (5, 4, 'Crash reproduced on Android 14.',               '2026-01-02 00:50:00'),
    (6, 4, 'Logs collected, waiting for developer fix.',    '2026-01-02 01:10:00');
