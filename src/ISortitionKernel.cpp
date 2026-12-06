#include "SortitionCore/ISortitionKernel.h"

namespace srt {

ISortitionKernel::ISortitionKernel() = default;

ISortitionKernel::~ISortitionKernel() = default;

SrtRegistry *ISortitionKernel::drawAlgorithms() { return &m_drawAlgorithms; }

SrtRegistry *ISortitionKernel::portionStrategies() { return &m_portionStrategies; }

SrtRegistry *ISortitionKernel::weightStrategies() { return &m_weightStrategies; }

SrtRegistry *ISortitionKernel::entrantFilters() { return &m_entrantFilters; }

SrtRegistry *ISortitionKernel::importers() { return &m_importers; }

SrtRegistry *ISortitionKernel::views() { return &m_views; }

SrtRegistry *ISortitionKernel::resultActions() { return &m_resultActions; }

} // namespace srt