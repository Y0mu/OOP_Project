#pragma once

#include <string>

namespace attendance {

class DatabaseManager;

// Demo scenario for the course project.
// Shows CRUD, polymorphism, marks and all reports,
// and saving/loading data.
class DemoScenario {
public:
    static void run(DatabaseManager& database,
                    const std::string& dataDirectory);
};

} // namespace attendance
