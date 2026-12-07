#ifndef THEATER_STATE_IO_H
#define THEATER_STATE_IO_H

#include "Collection.h"
#include "Hall.h"
#include "Performance.h"

#include <iosfwd>
#include <memory>

namespace StateIO {

using PerformancePtr = std::shared_ptr<Performance>;
using Catalog = Collection<PerformancePtr>;

constexpr int formatVersion = 2;
constexpr std::size_t maxRecords = 10000;
constexpr int maxRepertoireMinutes = 480;

void writeHeader(std::ostream& output);
void writeCatalog(std::ostream& output, const Catalog& catalog);
void writeHalls(
    std::ostream& output,
    const Collection<Hall>& halls,
    const Catalog& catalog);
void writeFooter(std::ostream& output);

void readHeader(std::istream& input);
Catalog readCatalog(std::istream& input);
Collection<Hall> readHalls(std::istream& input, const Catalog& catalog);
void readFooter(std::istream& input);

}

#endif