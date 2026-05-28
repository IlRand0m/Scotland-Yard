#pragma once
#include "Board.h"
#include "Evaluation.h"


struct AdditionalState {
public:
	Board board;
	Evaluation eval = { board };
	EvaluationAuxiliary aux;
};
