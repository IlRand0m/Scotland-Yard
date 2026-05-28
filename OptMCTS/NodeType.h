#pragma once

enum class NodeType {
	None,
	RootFug,
	RootDet,
	UnexploredFug,
	UnexploredDet,
	UnexploredAlt,
	PreExpandFug,
	PreExpandDet,
	PreExpandAlt,
	CentralFug,
	CentralDet,
	CentralAlt,
	LeafFug,
	LeafDet,
	LeafAlt,
	CentralDecidedFug,
	CentralDecidedDet,
	CentralDecidedAlt
};
