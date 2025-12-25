-- 02_fill_simple.sql
-- Заполнение большим количеством тестовых данных

SET search_path TO messenger;

-- 1. Очистка существующих данных (если есть)
TRUNCATE TABLE message_reactions, message_files, messages, chat_members, chats, users RESTART IDENTITY CASCADE;

-- 2. Добавить 20 пользователей
INSERT INTO users (username, email, password_hash, display_name, status) VALUES
('alice', 'alice@mail.com', 'pass123', 'Алиса Иванова', 'online'),
('bob', 'bob@mail.com', 'pass456', 'Боб Петров', 'online'),
('charlie', 'charlie@mail.com', 'pass789', 'Чарли Сидоров', 'away'),
('diana', 'diana@mail.com', 'pass012', 'Диана Смирнова', 'online'),
('eve', 'eve@mail.com', 'pass345', 'Ева Кузнецова', 'dnd'),
('frank', 'frank@mail.com', 'pass678', 'Фрэнк Попов', 'online'),
('grace', 'grace@mail.com', 'pass901', 'Грейс Васильева', 'away'),
('henry', 'henry@mail.com', 'pass234', 'Генри Павлов', 'online'),
('ivan', 'ivan@mail.com', 'pass567', 'Иван Семенов', 'online'),
('jane', 'jane@mail.com', 'pass890', 'Жанна Голубева', 'dnd'),
('kevin', 'kevin@mail.com', 'pass111', 'Кевин Орлов', 'online'),
('lisa', 'lisa@mail.com', 'pass222', 'Лиза Воробьева', 'away'),
('mike', 'mike@mail.com', 'pass333', 'Майк Соколов', 'online'),
('nina', 'nina@mail.com', 'pass444', 'Нина Лебедева', 'online'),
('oliver', 'oliver@mail.com', 'pass555', 'Оливер Козлов', 'dnd'),
('paul', 'paul@mail.com', 'pass666', 'Пол Новиков', 'away'),
('rachel', 'rachel@mail.com', 'pass777', 'Рейчел Морозова', 'online'),
('steve', 'steve@mail.com', 'pass888', 'Стив Виноградов', 'online'),
('tina', 'tina@mail.com', 'pass999', 'Тина Федорова', 'online'),
('umar', 'umar@mail.com', 'pass000', 'Умар Жуков', 'away');

-- 3. Создать 50 чатов (10 приватных, 30 групп, 10 каналов)
DO $$
DECLARE
    i INTEGER;
    chat_type_var VARCHAR(20);
    title_var VARCHAR(200);
BEGIN
    FOR i IN 1..50 LOOP
        IF i <= 10 THEN
            chat_type_var := 'private';
            title_var := 'Приватный чат ' || i;
        ELSIF i <= 40 THEN
            chat_type_var := 'group';
            title_var := 'Группа ' || (i - 10);
        ELSE
            chat_type_var := 'channel';
            title_var := 'Канал ' || (i - 40);
        END IF;
        
        INSERT INTO chats (chat_type, title, created_by, created_at)
        VALUES (
            chat_type_var,
            title_var,
            (SELECT user_id FROM users ORDER BY random() LIMIT 1),
            NOW() - (random() * interval '30 days')
        );
    END LOOP;
END $$;

-- 4. Добавить участников в чаты
-- Для приватных чатов: 2 участника
INSERT INTO chat_members (chat_id, user_id, role)
SELECT c.chat_id, u.user_id, 
    CASE WHEN u.user_id = c.created_by THEN 'owner' ELSE 'member' END
FROM chats c
CROSS JOIN LATERAL (
    SELECT user_id FROM users WHERE user_id != c.created_by ORDER BY random() LIMIT 1
) u
WHERE c.chat_type = 'private'
UNION ALL
SELECT c.chat_id, c.created_by, 'owner'
FROM chats c
WHERE c.chat_type = 'private';

-- Для групп: 5-15 участников
DO $$
DECLARE
    chat_record RECORD;
    num_members INTEGER;
    i INTEGER;
    added_users INTEGER[];
BEGIN
    FOR chat_record IN SELECT chat_id, created_by FROM chats WHERE chat_type = 'group' LOOP
        num_members := 5 + floor(random() * 11); -- от 5 до 15 участников
        added_users := ARRAY[chat_record.created_by];
        
        -- Добавляем создателя как owner
        INSERT INTO chat_members (chat_id, user_id, role) VALUES (chat_record.chat_id, chat_record.created_by, 'owner');
        
        -- Добавляем остальных участников
        FOR i IN 1..(num_members - 1) LOOP
            INSERT INTO chat_members (chat_id, user_id, role)
            SELECT chat_record.chat_id, u.user_id, 
                CASE WHEN random() < 0.2 THEN 'admin' ELSE 'member' END
            FROM users u
            WHERE u.user_id NOT IN (SELECT UNNEST(added_users))
            ORDER BY random()
            LIMIT 1
            ON CONFLICT DO NOTHING;
            
            added_users := array_append(added_users, 
                (SELECT user_id FROM users 
                 WHERE user_id NOT IN (SELECT UNNEST(added_users)) 
                 ORDER BY random() LIMIT 1));
        END LOOP;
    END LOOP;
END $$;

-- Для каналов: 10-20 участников
DO $$
DECLARE
    chat_record RECORD;
    num_members INTEGER;
    i INTEGER;
BEGIN
    FOR chat_record IN SELECT chat_id, created_by FROM chats WHERE chat_type = 'channel' LOOP
        num_members := 10 + floor(random() * 11); -- от 10 до 20 участников
        
        -- Добавляем создателя как owner
        INSERT INTO chat_members (chat_id, user_id, role) VALUES (chat_record.chat_id, chat_record.created_by, 'owner');
        
        -- Добавляем остальных участников
        FOR i IN 1..(num_members - 1) LOOP
            INSERT INTO chat_members (chat_id, user_id, role)
            SELECT chat_record.chat_id, u.user_id, 'member'
            FROM users u
            WHERE u.user_id != chat_record.created_by
            AND NOT EXISTS (
                SELECT 1 FROM chat_members cm 
                WHERE cm.chat_id = chat_record.chat_id AND cm.user_id = u.user_id
            )
            ORDER BY random()
            LIMIT 1
            ON CONFLICT DO NOTHING;
        END LOOP;
    END LOOP;
END $$;

-- 5. Добавить по 100 сообщений в каждый чат (всего 5000 сообщений)
DO $$
DECLARE
    chat_record RECORD;
    i INTEGER;
    message_content TEXT;
    sender_id_var INTEGER;
    message_date TIMESTAMP;
    base_date TIMESTAMP;
BEGIN
    FOR chat_record IN SELECT chat_id FROM chats LOOP
        -- Выбираем случайную дату в последние 30 дней для начала истории чата
        base_date := NOW() - (random() * interval '30 days');
        
        FOR i IN 1..100 LOOP
            -- Выбираем случайного участника чата как отправителя
            SELECT cm.user_id INTO sender_id_var
            FROM chat_members cm
            WHERE cm.chat_id = chat_record.chat_id
            ORDER BY random()
            LIMIT 1;
            
            -- Генерируем содержание сообщения
            message_content := CASE floor(random() * 8)
                WHEN 0 THEN 'Привет! Как дела?'
                WHEN 1 THEN 'Что нового?'
                WHEN 2 THEN 'Давай встретимся завтра'
                WHEN 3 THEN 'Посмотри это видео'
                WHEN 4 THEN 'Отличная работа!'
                WHEN 5 THEN 'Есть вопросы по проекту'
                WHEN 6 THEN 'Отправляю файл с документацией'
                ELSE '😊👍🎉'
            END;
            
            -- Случайная дата сообщения (от base_date до текущего момента)
            message_date := base_date + (random() * (NOW() - base_date));
            
            INSERT INTO messages (chat_id, sender_id, content, created_at)
            VALUES (chat_record.chat_id, sender_id_var, message_content || ' (сообщение ' || i || ')', message_date);
        END LOOP;
    END LOOP;
END $$;

-- 6. Добавить реакции на сообщения (примерно 500 реакций)
INSERT INTO message_reactions (message_id, user_id, emoji)
SELECT m.message_id, u.user_id,
    CASE floor(random() * 6)
        WHEN 0 THEN '👍'
        WHEN 1 THEN '❤️'
        WHEN 2 THEN '😂'
        WHEN 3 THEN '😮'
        WHEN 4 THEN '😢'
        ELSE '🔥'
    END
FROM messages m
CROSS JOIN users u
WHERE random() < 0.01  -- 1% сообщений получат реакции
LIMIT 500
ON CONFLICT DO NOTHING;

-- 7. Добавить файлы к сообщениям (примерно 200 файлов)
INSERT INTO message_files (message_id, user_id, file_name, file_type, file_size, file_url)
SELECT m.message_id, m.sender_id,
    CASE floor(random() * 5)
        WHEN 0 THEN 'document.pdf'
        WHEN 1 THEN 'image.jpg'
        WHEN 2 THEN 'video.mp4'
        WHEN 3 THEN 'presentation.pptx'
        ELSE 'data.xlsx'
    END,
    CASE floor(random() * 5)
        WHEN 0 THEN 'application/pdf'
        WHEN 1 THEN 'image/jpeg'
        WHEN 2 THEN 'video/mp4'
        WHEN 3 THEN 'application/vnd.ms-powerpoint'
        ELSE 'application/vnd.ms-excel'
    END,
    100000 + floor(random() * 9000000), -- размер 100KB - 9MB
    'https://files.messenger.com/' || md5(random()::text) || '/file'
FROM messages m
WHERE random() < 0.04  -- 4% сообщений с файлами
LIMIT 200;

-- 8. Обновить last_message_at в чатах
UPDATE chats c
SET last_message_at = (
    SELECT MAX(created_at)
    FROM messages m
    WHERE m.chat_id = c.chat_id
);

-- 9. Показать статистику
SELECT '=== СТАТИСТИКА БАЗЫ ДАННЫХ ===' as info;
SELECT 'Пользователи: ' || COUNT(*) FROM users
UNION ALL
SELECT 'Чаты: ' || COUNT(*) FROM chats
UNION ALL
SELECT 'Участники чатов: ' || COUNT(*) FROM chat_members
UNION ALL
SELECT 'Сообщения: ' || COUNT(*) FROM messages
UNION ALL
SELECT 'Реакции: ' || COUNT(*) FROM message_reactions
UNION ALL
SELECT 'Файлы: ' || COUNT(*) FROM message_files;