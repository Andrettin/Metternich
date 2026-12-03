#include "metternich.h"

#include "util/image_xbrz_util.h"

#include "util/image_util.h"

#include "xbrz.h"

namespace metternich::image {

QImage scale_xbrz(const QImage &src_image, const centesimal_int &scale_factor)
{
	return archimedes::image::scale<QImage::Format_ARGB32>(src_image, scale_factor, [](const size_t factor, const uint32_t *src, uint32_t *tgt, const int src_width, const int src_height) {
		xbrz::scale(factor, src, tgt, src_width, src_height, xbrz::ColorFormat::ARGB);
	});
}

QImage scale_xbrz(const QImage &src_image, const centesimal_int &scale_factor, const QSize &old_frame_size)
{
	return archimedes::image::scale<QImage::Format_ARGB32>(src_image, scale_factor, old_frame_size, [](const size_t factor, const uint32_t *src, uint32_t *tgt, const int src_width, const int src_height) {
		xbrz::scale(factor, src, tgt, src_width, src_height, xbrz::ColorFormat::ARGB);
	});
}

}
