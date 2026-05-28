#pragma once

enum class NodeType {
	None,
	RootFug,
	RootDet,
	UnexploredFug,
	UnexploredDet,
	PreExpandFug,
	PreExpandDet,
	CentralFug,
	CentralDet,
	LeafFug,
	LeafDet,
	CentralDecidedFug,
	CentralDecidedDet
};
