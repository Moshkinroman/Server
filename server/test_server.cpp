//Тестирование Calculator (среднее арифметическое, float)

#include <UnitTest++/UnitTest++.h>
#include <fstream>
#include <cmath>
#include <stdexcept>
#include <cstdio>


#include "Calculator.h"
#include "Authenticator.h"
#include "AuthDB.h"
#include "CLI.h"

// Имя тестового файла для AuthDB
#define TEST_DB_FILE "test_auth.conf"


SUITE(CalculatorTest) {

    // Тест 1.1: обычный вектор положительных чисел
    
    TEST(NormalPositiveVector) {
        Calculator calc;
        std::vector<float> vec = {10.0f, 20.0f, 30.0f, 40.0f};
        CHECK_CLOSE(25.0f, calc.average(vec), 0.001f);
    }

    // Тест 1.2: вектор с отрицательными числами
    
    TEST(MixedSignVector) {
        Calculator calc;
        std::vector<float> vec = {-10.0f, -20.0f, 30.0f};
        CHECK_CLOSE(0.0f, calc.average(vec), 0.001f);
    }

    // Тест 1.3: вектор из одного элемента
    TEST(SingleElementVector) {
        Calculator calc;
        std::vector<float> vec = {5.5f};
        CHECK_CLOSE(5.5f, calc.average(vec), 0.001f);
    }

    // Тест 1.4: вектор с одинаковыми значениями
    
    TEST(EqualElementsVector) {
        Calculator calc;
        std::vector<float> vec = {3.0f, 3.0f, 3.0f};
        CHECK_CLOSE(3.0f, calc.average(vec), 0.001f);
    }

    // Тест 1.5: пустой вектор 
    TEST(EmptyVector) {
        Calculator calc;
        std::vector<float> vec = {};
        CHECK_EQUAL(0.0f, calc.average(vec));
    }

    // Тест 1.6: вектор с дробными значениями
    
    TEST(FractionalVector) {
        Calculator calc;
        std::vector<float> vec = {1.5f, 2.5f, 3.5f, 4.5f};
        CHECK_CLOSE(3.0f, calc.average(vec), 0.001f);
    }

    // Тест 1.7: большие значения 
    TEST(LargeValuesVector) {
        Calculator calc;
        std::vector<float> vec = {80000.0f, 100000.0f, 120000.0f, 120000.0f};
        // (80000+100000+120000+120000)/4 = 105000
        CHECK_CLOSE(105000.0f, calc.average(vec), 1.0f);
    }
}


// МОДУЛЬ 2: Тестирование Authenticator (SHA-224, соль)


SUITE(AuthenticatorTest) {

    // Тест 2.1: соль имеет длину 16 символов
    TEST(SaltLength) {
        Authenticator auth;
        std::string salt = auth.generateSalt();
        CHECK_EQUAL(16, (int)salt.length());
    }

    // Тест 2.2: две последовательные соли различны
    TEST(SaltUniqueness) {
        Authenticator auth;
        std::string salt1 = auth.generateSalt();
        std::string salt2 = auth.generateSalt();
        CHECK(salt1 != salt2);
    }

    // Тест 2.3: соль состоит только из hex-символов
    TEST(SaltHexFormat) {
        Authenticator auth;
        std::string salt = auth.generateSalt();
        for (char c : salt) {
            bool is_hex = (c >= '0' && c <= '9') ||
                          (c >= 'A' && c <= 'F') ||
                          (c >= 'a' && c <= 'f');
            CHECK(is_hex);
        }
    }

    // Тест 2.4: верификация хеша с правильным паролем
    TEST(VerifyCorrectPassword) {
        Authenticator auth;
        std::string password = "P@ssW0rd";
        std::string salt = auth.generateSalt();

        // Вычисляем хеш так же, как это делает клиент
        std::string data = salt + password;
        std::string client_hash;
        CryptoPP::SHA224 sha224;
        CryptoPP::StringSource(data, true,
            new CryptoPP::HashFilter(sha224,
                new CryptoPP::HexEncoder(
                    new CryptoPP::StringSink(client_hash))));

        bool result = auth.verifySHA224(password, salt, client_hash);
        CHECK(result == true);
    }

    // Тест 2.5: верификация хеша с неправильным паролем 
    TEST(VerifyWrongPassword) {
        Authenticator auth;
        std::string correct_password = "P@ssW0rd";
        std::string wrong_password = "WrongPass";
        std::string salt = auth.generateSalt();

        std::string data = salt + wrong_password;
        std::string wrong_hash;
        CryptoPP::SHA224 sha224;
        CryptoPP::StringSource(data, true,
            new CryptoPP::HashFilter(sha224,
                new CryptoPP::HexEncoder(
                    new CryptoPP::StringSink(wrong_hash))));

        bool result = auth.verifySHA224(correct_password, salt, wrong_hash);
        CHECK(result == false);
    }

    // Тест 2.6: верификация с фиксированной солью и паролем
   
    TEST(VerifyDeterministic) {
        Authenticator auth;
        std::string password = "P@ssW0rd";
        std::string salt = "4F9C429F5C6884DB";  // фиксированная соль

        // Вычисляем хеш дважды
        std::string data = salt + password;
        std::string hash1, hash2;
        CryptoPP::SHA224 sha224;

        CryptoPP::StringSource(data, true,
            new CryptoPP::HashFilter(sha224,
                new CryptoPP::HexEncoder(
                    new CryptoPP::StringSink(hash1))));
        CryptoPP::StringSource(data, true,
            new CryptoPP::HashFilter(sha224,
                new CryptoPP::HexEncoder(
                    new CryptoPP::StringSink(hash2))));

        // Хеши должны совпадать
        CHECK_EQUAL(hash1, hash2);
        // И верификация должна проходить
        CHECK(auth.verifySHA224(password, salt, hash1) == true);
    }
}

// МОДУЛЬ 3: Тестирование AuthDB (работа с файлом)

struct AuthDBFixture {
    AuthDBFixture() {
        // Создаём тестовый файл с парами login:password
        std::ofstream file(TEST_DB_FILE);
        file << "user:P@ssW0rd\n";
        file << "admin:supersecret\n";
        file << "testuser:test123\n";
        file.close();
    }

    ~AuthDBFixture() {
        // Удаляем тестовый файл после теста
        std::remove(TEST_DB_FILE);
    }
};


struct EmptyDBFixture {
    EmptyDBFixture() {
        std::ofstream file(TEST_DB_FILE);
        file.close();
    }

    ~EmptyDBFixture() {
        std::remove(TEST_DB_FILE);
    }
};

SUITE(AuthDBTest) {

    // Тест 3.1: загрузка существующего файла без исключений
    TEST_FIXTURE(AuthDBFixture, LoadExistingFile) {
        AuthDB db;
        db.load(TEST_DB_FILE);
    }

    // Тест 3.2: поиск существующего логина
    TEST_FIXTURE(AuthDBFixture, HasExistingLogin) {
        AuthDB db;
        db.load(TEST_DB_FILE);
        CHECK(db.hasLogin("user") == true);
        CHECK(db.hasLogin("admin") == true);
        CHECK(db.hasLogin("testuser") == true);
    }

    // Тест 3.3: поиск несуществующего логина
    TEST_FIXTURE(AuthDBFixture, HasNonExistingLogin) {
        AuthDB db;
        db.load(TEST_DB_FILE);
        CHECK(db.hasLogin("nobody") == false);
        CHECK(db.hasLogin("") == false);
    }

    // Тест 3.4: получение пароля существующего пользователя
    TEST_FIXTURE(AuthDBFixture, GetExistingPassword) {
        AuthDB db;
        db.load(TEST_DB_FILE);
        CHECK_EQUAL("P@ssW0rd", db.getPassword("user"));
        CHECK_EQUAL("supersecret", db.getPassword("admin"));
        CHECK_EQUAL("test123", db.getPassword("testuser"));
    }

    // Тест 3.5: получение пароля несуществующего пользователя (исключение)
    TEST_FIXTURE(AuthDBFixture, GetNonExistingPassword) {
        AuthDB db;
        db.load(TEST_DB_FILE);
        CHECK_THROW(db.getPassword("nobody"), std::runtime_error);
    }

    // Тест 3.6: загрузка несуществующего файла (исключение)
    TEST(NonExistentFileThrows) {
        AuthDB db;
        CHECK_THROW(db.load("non_existent_file.conf"), std::runtime_error);
    }

    // Тест 3.7: загрузка пустого файла
    TEST_FIXTURE(EmptyDBFixture, LoadEmptyFile) {
        AuthDB db;
        db.load(TEST_DB_FILE);
        CHECK(db.hasLogin("user") == false);
    }
}


// МОДУЛЬ 4: Тестирование CLI (разбор параметров командной строки)


SUITE(CLITest) {

    // Тест 4.1: параметр -h возвращает false (справка)
    TEST(ShortHelp) {
        CLI cli;
        const char* argv[] = {"server", "-h", nullptr};
        int argc = 2;
        bool result = cli.parse(argc, const_cast<char**>(argv));
        CHECK(result == false);
    }

    // Тест 4.2: параметр --help возвращает false
    TEST(LongHelp) {
        CLI cli;
        const char* argv[] = {"server", "--help", nullptr};
        int argc = 2;
        bool result = cli.parse(argc, const_cast<char**>(argv));
        CHECK(result == false);
    }

    // Тест 4.3: справка с дополнительным параметром
    TEST(HelpWithPort) {
        CLI cli;
        const char* argv[] = {"server", "-h", "-p", "8080", nullptr};
        int argc = 4;
        bool result = cli.parse(argc, const_cast<char**>(argv));
        CHECK(result == false);
    }

    // Тест 4.4: только порт — используется значение по умолчанию для остальных
    TEST(OnlyPort) {
        CLI cli;
        const char* argv[] = {"server", "-p", "8080", nullptr};
        int argc = 3;
        bool result = cli.parse(argc, const_cast<char**>(argv));
        CHECK(result == true);
        CHECK_EQUAL(8080, cli.getParams().port);
    }

    // Тест 4.5: все параметры заданы явно
    TEST(AllParams) {
        CLI cli;
        const char* argv[] = {"server", "-p", "5000",
                              "-d", "/tmp/test.conf",
                              "-l", "/tmp/test.log", nullptr};
        int argc = 7;
        bool result = cli.parse(argc, const_cast<char**>(argv));
        CHECK(result == true);
        CHECK_EQUAL(5000, cli.getParams().port);
        CHECK_EQUAL("/tmp/test.conf", cli.getParams().dbPath);
        CHECK_EQUAL("/tmp/test.log", cli.getParams().logPath);
    }

    // Тест 4.6: длинные формы параметров
    TEST(LongParams) {
        CLI cli;
        const char* argv[] = {"server", "--port", "9000",
                              "--db", "/tmp/db.conf",
                              "--log", "/tmp/log.txt", nullptr};
        int argc = 7;
        bool result = cli.parse(argc, const_cast<char**>(argv));
        CHECK(result == true);
        CHECK_EQUAL(9000, cli.getParams().port);
    }

    // Тест 4.7: значения по умолчанию
    TEST(DefaultValues) {
        CLI cli;
        const char* argv[] = {"server", nullptr};
        int argc = 1;
        bool result = cli.parse(argc, const_cast<char**>(argv));
        CHECK(result == true);
        CHECK_EQUAL(33333, cli.getParams().port);
        CHECK_EQUAL("/etc/vcalc.conf", cli.getParams().dbPath);
        CHECK_EQUAL("/var/log/vcalc.log", cli.getParams().logPath);
    }

    // Тест 4.8: описание не пустое
    TEST(DescriptionNotEmpty) {
        CLI cli;
        std::string desc = cli.getDescription();
        CHECK(!desc.empty());
    }
}


int main() {
    return UnitTest::RunAllTests();
}
