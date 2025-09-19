#include "sheet.h"

#include "common.h"

#include <algorithm>
#include <functional>
#include <iostream>
#include <optional>

using namespace std::literals;


inline std::ostream& operator<<(std::ostream& output, const CellInterface::Value& value) {
    std::visit(
        [&](const auto& x) {
            output << x;
        },
        value);
    return output;
}


Sheet::~Sheet() {}

void Sheet::SetCell(Position pos, std::string text) {
    CheckValid(pos);
    
    if (printable_size_.rows < pos.row+1) {
        
        sheet_.resize(pos.row+1);

        for (size_t i = printable_size_.rows; i < sheet_.size(); ++i) {
            auto ptr = std::make_unique<Col>();
            sheet_[i] = std::move(ptr);
            sheet_[i]->resize(printable_size_.cols);
        }
        printable_size_.rows = pos.row + 1;
    }

    if (printable_size_.cols < pos.col+1) {
        for (size_t i = 0; i < sheet_.size(); ++i) { 
            sheet_[i]->resize(pos.col+1);
        }
        printable_size_.cols = pos.col + 1;
    }

    auto& cell = (*sheet_[pos.row])[pos.col];
    if (cell == nullptr) {
        auto cell_ptr = std::make_unique<Cell>(*this);
        cell = std::move(cell_ptr);
    }
    cell->Set(std::move(text));  
}

const CellInterface* Sheet::GetCell(Position pos) const {
    CheckValid(pos);

    if(pos.row >= printable_size_.rows || pos.col >= printable_size_.cols ){
        return nullptr;
    }
        
     if((*sheet_[pos.row])[pos.col] != nullptr){
        return (*sheet_[pos.row])[pos.col].get();
    } else {
        return nullptr;
    }
}
CellInterface* Sheet::GetCell(Position pos) {
    CheckValid(pos);
    
    if(pos.row >= printable_size_.rows || pos.col >= printable_size_.cols ){
        return nullptr;
    }
    
    if((*sheet_[pos.row])[pos.col] != nullptr){
        return (*sheet_[pos.row])[pos.col].get();
    } else {
        return nullptr;
    }
}

void Sheet::ClearCell(Position pos) {
    CheckValid(pos);

    if (pos.row + 1 > printable_size_.rows || pos.col + 1 > printable_size_.cols) {
        return;
    }

    (*sheet_[pos.row])[pos.col].reset(nullptr);

    ResetPrintableSize();
}

Size Sheet::GetPrintableSize() const {
   
    return printable_size_;
}

void Sheet::PrintValues(std::ostream& output) const {
    for (int i = 0; i < printable_size_.rows; ++i) {
        for (int b = 0; b < printable_size_.cols; ++b) {
            if ((*sheet_[i])[b] != nullptr) {

                output << (*sheet_[i])[b]->GetValue();
            }

            if (b < printable_size_.cols - 1) {
                output << "\t";
            }
        }
        output << std::endl;
    }
    
}

void Sheet::PrintTexts(std::ostream& output) const {
    for (int i = 0; i < printable_size_.rows; ++i) {
        for (int b = 0; b < printable_size_.cols; ++b) {
            if ((*sheet_[i])[b] != nullptr) {

                output << (*sheet_[i])[b]->GetText();
            }

            if (b < printable_size_.cols - 1) {
                output << "\t";
            }
        }
        output << std::endl;
    }
    
}

std::unique_ptr<SheetInterface> CreateSheet() {
    return std::make_unique<Sheet>();
}


void Sheet::ResetPrintableSize() {
    Size new_size;
    for (size_t i = sheet_.size(); i > 0; --i) {
        for (size_t b = sheet_[i - 1]->size(); b > 0; --b) {
            if ((*sheet_[i - 1])[b - 1] != nullptr) {
                new_size = { static_cast<int>(i), static_cast<int>(b) };
                printable_size_ = new_size;
                return;
            }
        }
    }
}

void Sheet::CheckValid(Position pos) const {
    if (!pos.IsValid()) {
        InvalidPositionException exc("Invalid Position");
        throw exc;
    }
}