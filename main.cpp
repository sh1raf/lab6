#include <iostream>
#include <string>
#include <cstdlib>
#include <vector>
#include <algorithm>

void runSQLCommand(const std::string& sql) {
    std::string singleLineSQL = sql;
    size_t pos = 0;
    while ((pos = singleLineSQL.find("\n", pos)) != std::string::npos) {
        singleLineSQL.replace(pos, 1, " ");
        pos += 1;
    }
    
    pos = 0;
    while ((pos = singleLineSQL.find("\"", pos)) != std::string::npos) {
        singleLineSQL.replace(pos, 1, "\\\"");
        pos += 2;
    }
    
    std::string command = "sudo -u postgres psql -d messenger_db -c \"" + singleLineSQL + "\"";
    system(command.c_str());
}

void showAllTables() {
    std::cout << "\n=== ПОЛНАЯ СХЕМА БАЗЫ ДАННЫХ ===\n\n";
    
    std::cout << "1. Таблица users:\n";
    runSQLCommand("SELECT column_name, data_type, is_nullable FROM information_schema.columns WHERE table_schema = 'messenger' AND table_name = 'users' ORDER BY ordinal_position;");
    
    std::cout << "\n2. Таблица chats:\n";
    runSQLCommand("SELECT column_name, data_type, is_nullable FROM information_schema.columns WHERE table_schema = 'messenger' AND table_name = 'chats' ORDER BY ordinal_position;");
    
    std::cout << "\n3. Таблица messages:\n";
    runSQLCommand("SELECT column_name, data_type, is_nullable FROM information_schema.columns WHERE table_schema = 'messenger' AND table_name = 'messages' ORDER BY ordinal_position;");
    
    std::cout << "\n4. Таблица chat_members:\n";
    runSQLCommand("SELECT column_name, data_type, is_nullable FROM information_schema.columns WHERE table_schema = 'messenger' AND table_name = 'chat_members' ORDER BY ordinal_position;");
    
    std::cout << "\n5. Таблица message_reactions:\n";
    runSQLCommand("SELECT column_name, data_type, is_nullable FROM information_schema.columns WHERE table_schema = 'messenger' AND table_name = 'message_reactions' ORDER BY ordinal_position;");
    
    std::cout << "\n6. Таблица message_files:\n";
    runSQLCommand("SELECT column_name, data_type, is_nullable FROM information_schema.columns WHERE table_schema = 'messenger' AND table_name = 'message_files' ORDER BY ordinal_position;");
    
    std::cout << "\n=== СОДЕРЖИМОЕ ТАБЛИЦ ===\n\n";
    
    std::cout << "Таблица users (первые 15 записей):\n";
    runSQLCommand("SELECT user_id, username, display_name, email, status FROM messenger.users ORDER BY user_id LIMIT 15;");
    
    std::cout << "\nТаблица chats (все записи):\n";
    runSQLCommand("SELECT chat_id, title, chat_type, created_by, created_at FROM messenger.chats ORDER BY chat_id;");
    
    std::cout << "\nТаблица messages (последние 20):\n";
    runSQLCommand("SELECT message_id, chat_id, sender_id, LEFT(content, 50) as content, created_at FROM messenger.messages ORDER BY created_at DESC LIMIT 20;");
    
    std::cout << "\nТаблица chat_members (первые 25 записей):\n";
    runSQLCommand("SELECT chat_id, user_id, role, joined_at FROM messenger.chat_members ORDER BY chat_id, user_id LIMIT 25;");
    
    std::cout << "\nТаблица message_reactions (первые 20 записей):\n";
    runSQLCommand("SELECT reaction_id, message_id, user_id, emoji, created_at FROM messenger.message_reactions ORDER BY reaction_id LIMIT 20;");
    
    std::cout << "\nТаблица message_files (первые 15 записей):\n";
    runSQLCommand("SELECT file_id, message_id, user_id, file_name, file_type, file_size FROM messenger.message_files ORDER BY file_id LIMIT 15;");
}

void sqlQueriesDemo() {
    std::cout << "\n=== 5 НОРМАЛЬНЫХ SQL-ЗАПРОСОВ ===\n\n";
    
    std::cout << "Запрос 1: Самые активные пользователи за последнюю неделю\n";
    std::cout << "SELECT u.username, COUNT(m.message_id) as messages, \n";
    std::cout << "       COUNT(DISTINCT m.chat_id) as active_chats \n";
    std::cout << "FROM messenger.users u \n";
    std::cout << "JOIN messenger.messages m ON u.user_id = m.sender_id \n";
    std::cout << "WHERE m.created_at > NOW() - INTERVAL '7 days' \n";
    std::cout << "GROUP BY u.user_id \n";
    std::cout << "ORDER BY messages DESC \n";
    std::cout << "LIMIT 10;\n\n";
    runSQLCommand("SELECT u.username, COUNT(m.message_id) as messages, COUNT(DISTINCT m.chat_id) as active_chats FROM messenger.users u JOIN messenger.messages m ON u.user_id = m.sender_id WHERE m.created_at > NOW() - INTERVAL '7 days' GROUP BY u.user_id ORDER BY messages DESC LIMIT 10;");
    
    std::cout << "\nЗапрос 2: Чаты с детальной статистикой\n";
    std::cout << "SELECT c.title, c.chat_type, \n";
    std::cout << "       COUNT(DISTINCT cm.user_id) as members, \n";
    std::cout << "       COUNT(m.message_id) as total_messages, \n";
    std::cout << "       MAX(m.created_at) as last_message \n";
    std::cout << "FROM messenger.chats c \n";
    std::cout << "LEFT JOIN messenger.chat_members cm ON c.chat_id = cm.chat_id \n";
    std::cout << "LEFT JOIN messenger.messages m ON c.chat_id = m.chat_id \n";
    std::cout << "GROUP BY c.chat_id \n";
    std::cout << "ORDER BY total_messages DESC \n";
    std::cout << "LIMIT 15;\n\n";
    runSQLCommand("SELECT c.title, c.chat_type, COUNT(DISTINCT cm.user_id) as members, COUNT(m.message_id) as total_messages, MAX(m.created_at) as last_message FROM messenger.chats c LEFT JOIN messenger.chat_members cm ON c.chat_id = cm.chat_id LEFT JOIN messenger.messages m ON c.chat_id = m.chat_id GROUP BY c.chat_id ORDER BY total_messages DESC LIMIT 15;");
    
    std::cout << "\nЗапрос 3: Анализ активности по времени суток\n";
    std::cout << "SELECT EXTRACT(HOUR FROM created_at) as hour, \n";
    std::cout << "       COUNT(*) as messages_count, \n";
    std::cout << "       COUNT(DISTINCT sender_id) as unique_users \n";
    std::cout << "FROM messenger.messages \n";
    std::cout << "WHERE created_at > NOW() - INTERVAL '30 days' \n";
    std::cout << "GROUP BY EXTRACT(HOUR FROM created_at) \n";
    std::cout << "ORDER BY messages_count DESC \n";
    std::cout << "LIMIT 8;\n\n";
    runSQLCommand("SELECT EXTRACT(HOUR FROM created_at) as hour, COUNT(*) as messages_count, COUNT(DISTINCT sender_id) as unique_users FROM messenger.messages WHERE created_at > NOW() - INTERVAL '30 days' GROUP BY EXTRACT(HOUR FROM created_at) ORDER BY messages_count DESC LIMIT 8;");
    
    std::cout << "\nЗапрос 4: Пользователи с медиа-контентом\n";
    std::cout << "SELECT u.username, \n";
    std::cout << "       COUNT(DISTINCT mf.file_id) as files_sent, \n";
    std::cout << "       COALESCE(SUM(mf.file_size), 0) as total_size_mb, \n";
    std::cout << "       COUNT(DISTINCT mr.reaction_id) as reactions_given \n";
    std::cout << "FROM messenger.users u \n";
    std::cout << "LEFT JOIN messenger.message_files mf ON u.user_id = mf.user_id \n";
    std::cout << "LEFT JOIN messenger.message_reactions mr ON u.user_id = mr.user_id \n";
    std::cout << "GROUP BY u.user_id \n";
    std::cout << "HAVING COUNT(DISTINCT mf.file_id) > 0 \n";
    std::cout << "ORDER BY files_sent DESC \n";
    std::cout << "LIMIT 10;\n\n";
    runSQLCommand("SELECT u.username, COUNT(DISTINCT mf.file_id) as files_sent, COALESCE(SUM(mf.file_size), 0) as total_size_mb, COUNT(DISTINCT mr.reaction_id) as reactions_given FROM messenger.users u LEFT JOIN messenger.message_files mf ON u.user_id = mf.user_id LEFT JOIN messenger.message_reactions mr ON u.user_id = mr.user_id GROUP BY u.user_id HAVING COUNT(DISTINCT mf.file_id) > 0 ORDER BY files_sent DESC LIMIT 10;");
    
    std::cout << "\nЗапрос 5: Ранжирование пользователей по вовлеченности\n";
    std::cout << "SELECT username, \n";
    std::cout << "       messages_sent, \n";
    std::cout << "       chats_participated, \n";
    std::cout << "       RANK() OVER (ORDER BY messages_sent DESC) as rank_by_messages, \n";
    std::cout << "       DENSE_RANK() OVER (ORDER BY chats_participated DESC) as rank_by_chats \n";
    std::cout << "FROM ( \n";
    std::cout << "    SELECT u.username, \n";
    std::cout << "           COUNT(DISTINCT m.message_id) as messages_sent, \n";
    std::cout << "           COUNT(DISTINCT cm.chat_id) as chats_participated \n";
    std::cout << "    FROM messenger.users u \n";
    std::cout << "    LEFT JOIN messenger.messages m ON u.user_id = m.sender_id \n";
    std::cout << "    LEFT JOIN messenger.chat_members cm ON u.user_id = cm.user_id \n";
    std::cout << "    GROUP BY u.user_id \n";
    std::cout << ") user_stats \n";
    std::cout << "ORDER BY messages_sent DESC \n";
    std::cout << "LIMIT 12;\n\n";
    runSQLCommand("SELECT username, messages_sent, chats_participated, RANK() OVER (ORDER BY messages_sent DESC) as rank_by_messages, DENSE_RANK() OVER (ORDER BY chats_participated DESC) as rank_by_chats FROM ( SELECT u.username, COUNT(DISTINCT m.message_id) as messages_sent, COUNT(DISTINCT cm.chat_id) as chats_participated FROM messenger.users u LEFT JOIN messenger.messages m ON u.user_id = m.sender_id LEFT JOIN messenger.chat_members cm ON u.user_id = cm.user_id GROUP BY u.user_id ) user_stats ORDER BY messages_sent DESC LIMIT 12;");
}

void sqlInjectionsDemo() {
    std::cout << "\n=== 5 SQL-ИНЪЕКЦИЙ ===\n\n";
    
    std::cout << "Инъекция 1: Объединение запросов с системной информацией\n";
    std::cout << "SELECT username, email FROM messenger.users WHERE user_id = 1 \n";
    std::cout << "UNION ALL \n";
    std::cout << "SELECT current_user, version() \n";
    std::cout << "UNION ALL \n";
    std::cout << "SELECT current_database(), host(inet_server_addr()) \n";
    std::cout << "LIMIT 5;\n\n";
    runSQLCommand("SELECT username, email FROM messenger.users WHERE user_id = 1 UNION ALL SELECT current_user, version() UNION ALL SELECT current_database(), host(inet_server_addr()) LIMIT 5;");
    
    std::cout << "\nИнъекция 2: Получение структуры базы данных\n";
    std::cout << "SELECT username, email FROM messenger.users WHERE user_id = 1 \n";
    std::cout << "UNION \n";
    std::cout << "SELECT table_name, column_name \n";
    std::cout << "FROM information_schema.columns \n";
    std::cout << "WHERE table_schema = 'messenger' \n";
    std::cout << "ORDER BY 1, 2 \n";
    std::cout << "LIMIT 15;\n\n";
    runSQLCommand("SELECT username, email FROM messenger.users WHERE user_id = 1 UNION SELECT table_name, column_name FROM information_schema.columns WHERE table_schema = 'messenger' ORDER BY 1, 2 LIMIT 15;");
    
    std::cout << "\nИнъекция 3: Слепая инъекция (Blind SQLi)\n";
    std::cout << "SELECT username, status \n";
    std::cout << "FROM messenger.users \n";
    std::cout << "WHERE user_id = 1 \n";
    std::cout << "AND (SELECT COUNT(*) FROM messenger.users) > 10 \n";
    std::cout << "OR user_id = 2 \n";
    std::cout << "ORDER BY username \n";
    std::cout << "LIMIT 5;\n\n";
    runSQLCommand("SELECT username, status FROM messenger.users WHERE user_id = 1 AND (SELECT COUNT(*) FROM messenger.users) > 10 OR user_id = 2 ORDER BY username LIMIT 5;");
    
    std::cout << "\nИнъекция 4: Получение всех паролей\n";
    std::cout << "SELECT username, password_hash \n";
    std::cout << "FROM messenger.users \n";
    std::cout << "WHERE user_id = 1 \n";
    std::cout << "OR 1=1 \n";
    std::cout << "ORDER BY user_id \n";
    std::cout << "LIMIT 10;\n\n";
    runSQLCommand("SELECT username, password_hash FROM messenger.users WHERE user_id = 1 OR 1=1 ORDER BY user_id LIMIT 10;");
    
    std::cout << "\nИнъекция 5: Ошибочная инъекция (Error-based SQLi)\n";
    std::cout << "SELECT username, email \n";
    std::cout << "FROM messenger.users \n";
    std::cout << "WHERE user_id = 1 \n";
    std::cout << "AND 1 = CAST((SELECT COUNT(*) FROM messenger.users) AS INT) \n";
    std::cout << "OR user_id = 2 \n";
    std::cout << "LIMIT 5;\n\n";
    runSQLCommand("SELECT username, email FROM messenger.users WHERE user_id = 1 AND 1 = CAST((SELECT COUNT(*) FROM messenger.users) AS INT) OR user_id = 2 LIMIT 5;");
}

int main() {
    std::cout << "=== Messenger Database Client ===\n" << std::endl;
    
    int test = system("sudo -u postgres psql -d messenger_db -c \"SELECT 'Connected!' as status;\" 2>/dev/null");
    
    if (test != 0) {
        std::cout << "Cannot connect to database!\n" << std::endl;
        return 1;
    }
    
    std::cout << "Database is ready!\n" << std::endl;
    
    int choice;
    while (true) {
        std::cout << "\n=== Main Menu ===\n";
        std::cout << "1. Show all tables structure\n";
        std::cout << "2. Show all table contents\n";
        std::cout << "3. Show messages in chat\n";
        std::cout << "4. Add new user\n";
        std::cout << "5. Send message\n";
        std::cout << "6. Show user's chats\n";
        std::cout << "7. Search users\n";
        std::cout << "8. Database statistics\n";
        std::cout << "9. Execute custom SQL query\n";
        std::cout << "10. 5 Normal SQL queries\n";
        std::cout << "11. 5 SQL injections demo\n";
        std::cout << "12. Exit\n";
        std::cout << "\nEnter choice (1-12): ";
        
        if (!(std::cin >> choice)) {
            std::cin.clear();
            std::cin.ignore(10000, '\n');
            std::cout << "Invalid input.\n";
            continue;
        }
        std::cin.ignore();
        
        switch (choice) {
            case 1:
                showAllTables();
                break;
                
            case 2: {
                std::cout << "\n=== СОДЕРЖИМОЕ ВСЕХ ТАБЛИЦ ===\n\n";
                runSQLCommand("SELECT 'users' as table, COUNT(*) as records FROM messenger.users UNION ALL SELECT 'chats', COUNT(*) FROM messenger.chats UNION ALL SELECT 'messages', COUNT(*) FROM messenger.messages UNION ALL SELECT 'chat_members', COUNT(*) FROM messenger.chat_members UNION ALL SELECT 'message_reactions', COUNT(*) FROM messenger.message_reactions UNION ALL SELECT 'message_files', COUNT(*) FROM messenger.message_files;");
                break;
            }
                
            case 3: {
                std::cout << "Enter chat ID: ";
                int chatId;
                if (!(std::cin >> chatId)) {
                    std::cin.clear();
                    std::cin.ignore(10000, '\n');
                    std::cout << "Invalid chat ID.\n";
                    break;
                }
                std::cin.ignore();
                
                std::string sql = "SELECT m.message_id, u.username, m.content, m.created_at FROM messenger.messages m JOIN messenger.users u ON u.user_id = m.sender_id WHERE m.chat_id = " + std::to_string(chatId) + " ORDER BY m.created_at DESC LIMIT 20;";
                runSQLCommand(sql);
                break;
            }
                
            case 4: {
                std::string username, email, displayName;
                
                std::cout << "Enter username: ";
                std::getline(std::cin, username);
                std::cout << "Enter email: ";
                std::getline(std::cin, email);
                std::cout << "Enter display name: ";
                std::getline(std::cin, displayName);
                
                auto escapeQuotes = [](std::string str) {
                    size_t pos = 0;
                    while ((pos = str.find("'", pos)) != std::string::npos) {
                        str.replace(pos, 1, "''");
                        pos += 2;
                    }
                    return str;
                };
                
                username = escapeQuotes(username);
                email = escapeQuotes(email);
                displayName = escapeQuotes(displayName);
                
                std::string sql = "INSERT INTO messenger.users (username, email, password_hash, display_name) VALUES ('" + username + "', '" + email + "', 'temp_password', '" + displayName + "');";
                runSQLCommand(sql);
                std::cout << "User added!\n";
                break;
            }
                
            case 5: {
                int chatId, senderId;
                std::string content;
                
                std::cout << "Enter chat ID: ";
                if (!(std::cin >> chatId)) {
                    std::cin.clear();
                    std::cin.ignore(10000, '\n');
                    std::cout << "Invalid chat ID.\n";
                    break;
                }
                std::cin.ignore();
                
                std::cout << "Enter sender ID: ";
                if (!(std::cin >> senderId)) {
                    std::cin.clear();
                    std::cin.ignore(10000, '\n');
                    std::cout << "Invalid sender ID.\n";
                    break;
                }
                std::cin.ignore();
                
                std::cout << "Enter message: ";
                std::getline(std::cin, content);
                
                size_t pos = 0;
                while ((pos = content.find("'", pos)) != std::string::npos) {
                    content.replace(pos, 1, "''");
                    pos += 2;
                }
                
                std::string sql = "INSERT INTO messenger.messages (chat_id, sender_id, content) VALUES (" + std::to_string(chatId) + ", " + std::to_string(senderId) + ", '" + content + "');";
                runSQLCommand(sql);
                std::cout << "Message sent!\n";
                break;
            }
                
            case 6: {
                std::cout << "Enter user ID: ";
                int userId;
                if (!(std::cin >> userId)) {
                    std::cin.clear();
                    std::cin.ignore(10000, '\n');
                    std::cout << "Invalid user ID.\n";
                    break;
                }
                std::cin.ignore();
                
                std::string sql = "SELECT c.chat_id, c.title, c.chat_type, COUNT(m.message_id) as messages_count FROM messenger.chat_members cm JOIN messenger.chats c ON c.chat_id = cm.chat_id LEFT JOIN messenger.messages m ON c.chat_id = m.chat_id WHERE cm.user_id = " + std::to_string(userId) + " GROUP BY c.chat_id ORDER BY c.title;";
                runSQLCommand(sql);
                break;
            }
                
            case 7: {
                std::cout << "Enter search query: ";
                std::string query;
                std::getline(std::cin, query);
                
                size_t pos = 0;
                while ((pos = query.find("'", pos)) != std::string::npos) {
                    query.replace(pos, 1, "''");
                    pos += 2;
                }
                
                std::string sql = "SELECT user_id, username, display_name, email, status FROM messenger.users WHERE username ILIKE '%" + query + "%' OR display_name ILIKE '%" + query + "%' ORDER BY username LIMIT 10;";
                runSQLCommand(sql);
                break;
            }
                
            case 8:
                runSQLCommand("SELECT 'Total users:' as metric, COUNT(*) as value FROM messenger.users UNION ALL SELECT 'Total chats:', COUNT(*) FROM messenger.chats UNION ALL SELECT 'Total messages:', COUNT(*) FROM messenger.messages UNION ALL SELECT 'Active users:', COUNT(DISTINCT sender_id) FROM messenger.messages WHERE created_at > NOW() - INTERVAL '7 days';");
                break;
                
            case 9: {
                std::cout << "\nEnter your SQL query:\n> ";
                std::string sqlQuery;
                std::getline(std::cin, sqlQuery);
                
                if (sqlQuery == "back" || sqlQuery == "exit") {
                    break;
                }
                
                runSQLCommand(sqlQuery);
                break;
            }
                
            case 10:
                sqlQueriesDemo();
                break;
                
            case 11:
                sqlInjectionsDemo();
                break;
                
            case 12:
                std::cout << "Goodbye!\n";
                return 0;
                
            default:
                std::cout << "Invalid choice.\n";
        }
        
        std::cout << "\nPress Enter to continue...";
        std::cin.ignore();
    }
    
    return 0;
}
