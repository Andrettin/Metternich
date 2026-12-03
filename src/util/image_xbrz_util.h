#pragma once

namespace archimedes {
	template <int N>
	class fractional_int;

	using centesimal_int = fractional_int<2>;
}

namespace metternich::image {

[[nodiscard]] extern QImage scale_xbrz(const QImage &src_image, const centesimal_int &scale_factor);

[[nodiscard]] extern QImage scale_xbrz(const QImage &src_image, const centesimal_int &scale_factor, const QSize &old_frame_size);

}
