#pragma once
#include <iosfwd>
#include <list>
#include <map>
#include <utility>
#include <vector>

#include "OptimizedGraph.h"
#include "TriDistMatrix.h"


class Distances {
public:
	Distances() = delete;
	Distances(const Distances&) = default;
	Distances(Distances&&) = default;
	Distances& operator=(const Distances&) = default;
	Distances& operator=(Distances&&) = default;
	~Distances() = default;

	Distances(const OptimizedGraph& graph);

	std::map<std::size_t, TriDistMatrix> get_map() const;
	std::map<std::size_t, std::pair<std::size_t, std::size_t>> get_map_indir1() const;
	std::map<std::size_t, std::pair<std::size_t, std::size_t>> get_map_indir2() const;

	using PerTaxVec = std::list<TriDistMatrix>;
	using PerBusVec = std::list<PerTaxVec>;
	using PerUndVec = std::list<PerBusVec>;
	PerUndVec m_dists;
	TriDistMatrix m_quickDists;

	struct CompressionData {
	public:
		struct OldIndex {
		public:
			unsigned und;
			unsigned bus;
			unsigned tax;

			friend constexpr bool operator==(OldIndex l, OldIndex r) noexcept;
			friend constexpr bool operator<(OldIndex l, OldIndex r) noexcept;
		};

		struct IndexDataPair {
		public:
			OldIndex oldIndex;
			const TriDistMatrix* dataPtr;
		};

		struct CompressedIndexData {
		public:
			std::vector<OldIndex> oldIndices;
			const TriDistMatrix* dataPtr;
			unsigned plainIndex;
		};

		CompressionData(const PerUndVec& m_dists);

		std::vector<IndexDataPair> rawData;
		std::vector<CompressedIndexData> compressedData;
	};

	CompressionData m_compressionData;
};

std::ostream& operator<<(std::ostream& os, const Distances& dists);
void write(std::ostream& os, const Distances& dists);
void write_quickdist(std::ostream& os, const Distances& dists);
void write_compressed(std::ostream& os, const Distances& dists);
void write_compressed_bin(std::ostream& os, const Distances& dists);
