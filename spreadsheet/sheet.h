#pragma once

#include "cell.h"
#include "common.h"
#include  <unordered_set>
#include <functional>


class Sheet : public SheetInterface {
public:
    ~Sheet();

    void SetCell(Position pos, std::string text) override;

    const CellInterface* GetCell(Position pos) const override;
    CellInterface* GetCell(Position pos) override;

    void ClearCell(Position pos) override;

    Size GetPrintableSize() const override;

    void PrintValues(std::ostream& output) const override;
    void PrintTexts(std::ostream& output) const override;

	// Можете дополнить ваш класс нужными полями и методами

 

private:
    using Col = std::vector<std::unique_ptr<Cell>>;
    std::vector<std::unique_ptr<Col>> sheet_;
    Size printable_size_ = { 0, 0};
    void ResetPrintableSize();

    void CheckValid(Position pos) const;
};