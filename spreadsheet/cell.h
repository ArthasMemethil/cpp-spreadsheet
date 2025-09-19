#pragma once

#include "common.h"
#include "formula.h"

#include <functional>
#include <unordered_set>
#include <optional>

class Sheet;

class Cell : public CellInterface {
public:
    Cell(Sheet& sheet);
    ~Cell();

    void Set(std::string text);
    void Clear();

    Value GetValue() const override;
    std::string GetText() const override;
    std::vector<Position> GetReferencedCells() const override;

    bool IsReferenced() const;

    void CellInvalidateCache() {
        impl_->InvalidateCache();
    }
    std::unordered_set<Cell*> Get_Reference_on_() {
        return reference_on_;
    }

private:
    // Добавьте поля и методы для связи с таблицей, проверки циклических 
    // зависимостей, графа зависимостей и т. д.

    class Impl;
    class EmptyImpl;
    class TextImpl;
    class FormulaImpl;

    void СacheInavalidation(std::unordered_set<Cell*> reference_on);

    void FindCircularDependency(Cell* this_cell);

    void ClearCache(std::vector<Position> list, std::vector<bool> just_new);

    void CheckCircularDependency(std::vector<Position> list, std::unordered_set<Cell*> reference_to_temp);

    Sheet& sheet_;
    std::unordered_set<Cell*> reference_on_; // ячейки  которые ссылаются  на эту 
    std::unordered_set<Cell*> reference_to_;// ячейки на которые ссылается эта

    std::unique_ptr<Impl> impl_;


    class Impl {
    public:
        virtual ~Impl() = default;

        virtual Value GetValue() const = 0;

        virtual std::string GetText() const = 0;

        virtual std::vector<Position> GetReferencedCells() const { return {}; };
        virtual void InvalidateCache() { return; }

    };



    class EmptyImpl : public Impl {
    public:
        Value GetValue() const override {


            Value result = empty_cell_;
            return result;
        }

        std::string GetText() const override {
            return empty_cell_;
        }

    private:
        std::string empty_cell_ = "";
    };

    class TextImpl : public Impl {
    public:
        explicit TextImpl(std::string& text) :text_(text) {}


        Value GetValue() const override {
            Value result;
            if (text_[0] == ESCAPE_SIGN) {
                std::string t = text_.substr(1);
                result = t;
            }
            else {
                result = text_;
            }

            return result;
        }

        std::string GetText() const override {
            return text_;
        }
    private:
        std::string text_;
    };

    class FormulaImpl : public Impl {
    public:
        explicit FormulaImpl(std::string text, const SheetInterface& sheet):sheet_in_impl_(sheet){
            try {
                formula_ = ParseFormula(text);
                cache_ = formula_->Evaluate(sheet_in_impl_);
                result_text_ = "=" + formula_ -> GetExpression();
            }
            catch (FormulaException& e) {
                throw e;
            }
        }

        Value GetValue() const override {
            Value result;

            if (cache_ != std::nullopt) {
                try {
                    auto cache = cache_.value();
                    result =  std::get<double>(cache);
                }
                catch (...) {
                    auto cache = cache_.value();
                    result = std::get<FormulaError>(cache);
                }
            }
            else {
                cache_ = formula_->Evaluate(sheet_in_impl_);
                try {
                    auto cache = cache_.value();
                    result = std::get<double>(cache);
                }
                catch (...) {
                    auto cache = cache_.value();
                    result = std::get<FormulaError>(cache);
                }
            }
            
            return result;
        }


        std::string GetText() const override {

            return result_text_;
        }

        virtual std::vector<Position> GetReferencedCells() const override {
             return formula_->GetReferencedCells();
        }

        virtual void InvalidateCache() override { 
            cache_.reset();
        }

    private:


        const SheetInterface& sheet_in_impl_;
        std::string result_text_;
        std::unique_ptr<FormulaInterface> formula_;  
        mutable std::optional<FormulaInterface::Value> cache_;
    };
};