#include "cell.h"
#include "sheet.h"

#include <cassert>
#include <iostream>
#include <string>
#include <optional>

// Реализуйте следующие методы
Cell::Cell(Sheet& sheet):sheet_(sheet){
	EmptyImpl emp;
	impl_ = std::make_unique<EmptyImpl>(emp);
}

Cell::~Cell() = default;

void Cell::Set(std::string text) {
	std::unique_ptr<Impl> impl;

	if (text.empty()) {
		impl = std::make_unique<EmptyImpl>();

	} else if (text[0] == FORMULA_SIGN) {
		try {
			std::string formula = text.substr(1);
			impl = std::move(std::make_unique<FormulaImpl>(formula, sheet_));
		}
		catch (FormulaException& e ) {
            throw e;
		}  
	} else {
		TextImpl t(text);
		impl = std::make_unique<TextImpl>(t);
	}

	std::unordered_set<Cell*> reference_to_temp = this->reference_to_;
	this->reference_to_.clear();
	auto list = impl->GetReferencedCells();
	CheckCircularDependency(list, reference_to_temp);

	if (IsReferenced()) {
		СacheInavalidation(this->reference_on_);
	}

	impl_ = std::move(impl);

}

void Cell::Clear() {
	EmptyImpl emp;
	impl_ = std::make_unique<EmptyImpl>(emp); 

	for (auto ptr : reference_to_) {
		ptr->reference_on_.erase(this);
	}
	reference_to_.clear();// ячейки на которые ссылается эта
}

Cell::Value Cell::GetValue() const { 
	return impl_->GetValue();
}
std::string Cell::GetText() const {
	return impl_->GetText();
}

void Cell::FindCircularDependency(Cell* this_cell) {
	for (auto ptr : reference_to_) {
		if (this_cell == ptr) {
			throw  CircularDependencyException("Self reference has found");
		}
		else {
			ptr->FindCircularDependency(this_cell);
		}
	}
}

void Cell::СacheInavalidation(std::unordered_set<Cell*> reference_on) {
	for (auto cell_ptr : reference_on) {
		cell_ptr->CellInvalidateCache();
		if (cell_ptr->IsReferenced()) {
			СacheInavalidation(cell_ptr->Get_Reference_on_());
		}
	}
}

bool Cell::IsReferenced() const
{
	if (reference_on_.size() == 0) {
		return false;
	}
	return true;
}

std::vector<Position> Cell::GetReferencedCells() const {
	return impl_->GetReferencedCells();
}

void Cell::ClearCache(std::vector<Position> list, std::vector<bool> just_new) {
	int i = 0;
	for (auto const position : list) {
		if (just_new[i]) {
			sheet_.ClearCell(position);
		}
		++i;
	}
}

void Cell::CheckCircularDependency(std::vector<Position> list, std::unordered_set<Cell*> reference_to_temp) {
	std::vector<bool> just_new;
	for (auto const position : list) {
		auto cell_ptr = reinterpret_cast<Cell*>(sheet_.GetCell(position));
		if (cell_ptr == nullptr) {
			sheet_.SetCell(position, "");
			cell_ptr = reinterpret_cast<Cell*>(sheet_.GetCell(position));
			this->reference_to_.insert(cell_ptr);
			just_new.push_back(true);

		}
		else {
			this->reference_to_.insert(cell_ptr);
			just_new.push_back(false);

		}
	}

	try {
		FindCircularDependency(this);

		for (auto ptr : reference_to_temp) {
			ptr->reference_on_.erase(this);
		}

		for (auto ptr : this->reference_to_) {
			ptr->reference_on_.insert(this);

		}
	}
	catch (...) {
		ClearCache(list, just_new);
		this->reference_to_ = reference_to_temp;
		throw CircularDependencyException("Self reference has found");
	}

}