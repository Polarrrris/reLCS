// base::cColourQuantizer (0x250678-0x253BF8): the best colours for a picture with a palette; see colourquantizer.h
#include "types.h"
#include "stl.h"
#include "colourquantizer.h"
#include "image.h"

extern "C" float powf(float, float);
extern "C" float floorf(float);

namespace base {

// A colour of the picture
struct sUsedColour {
	sQuantColour m_colour; // 0x00
	int32 m_count; // 0x20: pixels
	double m_key; // 0x28: for sorting

	sUsedColour() {}
};

// Colours that get the same entry of the palette
struct sColourBox {
	sQuantColour m_mean; // 0x00
	double m_weight; // 0x20: number of pixels
	sQuantColour m_axis; // 0x28
	double m_variance; // 0x48
	int32 m_first, m_count; // 0x50

	sColourBox() {}
};

void
cColourQuantizer::ClearTable()
{
	m_numColours = 0;
	for (int32 i = 0; i < 32; i++)
		for (int32 j = 0; j < 32; j++)
			for (int32 k = 0; k < 32; k++)
				if (m_nearest[i][j][k]) {
					delete[] m_nearest[i][j][k];
					m_nearest[i][j][k] = nil;
				}
}

void
cColourQuantizer::AddColour(int32 alpha, int32 red, int32 green, int32 blue, int32 count)
{
	cTree16Node<cColourQuantizerTally> *node = m_tree.FindOrAdd(alpha, red, green, blue, m_depth);
	if (node->m_data.m_count == 0)
		m_numUsedColours++;
	node->m_data.m_count += count;
}

void
cColourQuantizer::AddImage(const cImage &image)
{
	for (uint32 y = 0; y < image.m_height; y++)
		for (uint32 x = 0; x < image.m_width; x++) {
			sImageColour colour = image.GetPixel(x, y);
			AddColour(colour.a, colour.r, colour.g, colour.b, 1);
		}
}

// Eigenvalues (on the diagonal of a afterwards) and eigenvectors (columns of v) of a symmetrical matrix with the method
// of Jacobi
static void
FindEigenvectors(int32 n, double (*a)[4], double (*v)[4], double epsilon)
{
	int32 sweep, p, q, i;
	double c, s, x, y;
	bool done = false;
	for (sweep = 0; sweep < 10 && !done; sweep++) {
		done = true;
		for (p = 0; p < n - 1; p++)
			for (q = p + 1; q < n; q++) {
				if (__builtin_fabsf(a[p][q]) < epsilon)
					continue;
				done = false;
				x = (a[p][p] - a[q][q]) * 0.5;
				y = a[p][q];
				double ratio = x / y;
				double sin2 = 1.0f / SqrtAsm(ratio * ratio + 1.0);
				if (y < 0.0)
					sin2 = -sin2;
				double cos2 = ratio * sin2;
				if (cos2 > 0.0) {
					c = __builtin_sqrtf((cos2 + 1.0) * 0.5);
					s = sin2 / c * 0.5;
				} else {
					s = __builtin_sqrtf((1.0 - cos2) * 0.5);
					c = sin2 / s * 0.5;
				}
				double sum = a[p][p] + a[q][q];
				double first = sum * 0.5 + x * cos2 + y * sin2;
				a[p][p] = first;
				a[q][q] = sum - first;
				a[p][q] = a[q][p] = 0.0;
				for (i = 0; i < n; i++)
					if (i != p && i != q) {
						x = a[i][p];
						y = a[i][q];
						a[i][p] = a[p][i] = x * c + y * s;
						a[i][q] = a[q][i] = -x * s + y * c;
					}
				for (i = 0; i < n; i++) {
					x = v[i][p];
					y = v[i][q];
					v[i][p] = x * c + y * s;
					v[i][q] = -x * s + y * c;
				}
			}
	}
}

struct sSplitSide {
	sQuantColour m_sum, m_variance;
	double m_weight;

	sSplitSide() {}
};

static inline double
Max(float a, const double &b)
{
	return a < b ? b : a;
}

static inline double
Total(const sQuantColour &l, const sQuantColour &r)
{
	double x = l.x, y = l.y, z = l.z, a = l.a;
	double x2 = r.x, y2 = r.y, z2 = r.z, a2 = r.a;
	return (x + y + z + a) + (x2 + y2 + z2 + a2);
}

// The number of colours for the first box so that the sum of the variances is smallest; colours go one by one from the
// right to the left side
static int32
FindSplit(sUsedColour **colours, int32 first, int32 count)
{
	sSplitSide left, right;
	sQuantColour oldMean, mean, delta, sum;
	sQuantColour colour, weighted;
	int32 i;
	int32 bestSplit = 0;
	double best = 1e999;
	double weight;
	left.m_sum.Set(0.0, 0.0, 0.0, 0.0);
	left.m_variance.Set(0.0, 0.0, 0.0, 0.0);
	left.m_weight = 0.0;
	right.m_sum.Set(0.0, 0.0, 0.0, 0.0);
	right.m_variance.Set(0.0, 0.0, 0.0, 0.0);
	right.m_weight = 0.0;
	sUsedColour **used = &colours[first];
	for (i = 0; i < count; i++, used++) {
		colour = (*used)->m_colour;
		weight = (*used)->m_count;
		weighted = colour * weight;
		right.m_sum += weighted;
		right.m_variance += weighted * colour;
		right.m_weight += weight;
	}
	oldMean = right.m_sum / right.m_weight;
	right.m_variance += oldMean.Square() * right.m_weight - oldMean * 2.0 * right.m_sum;
	used = &colours[first];
	for (i = 1; i < count; i++, used++) {
		colour = (*used)->m_colour;
		weight = (*used)->m_count;
		weighted = colour * weight;

		oldMean = left.m_sum / Max(1.0f, left.m_weight);
		double newWeight = Max(1.0f, left.m_weight + weight);
		delta = (mean = (sum = left.m_sum + weighted) / newWeight) - oldMean;
		left.m_sum = sum;
		left.m_variance += delta.Square() * left.m_weight;
		left.m_weight = newWeight;
		left.m_variance += (colour - mean).Square() * weight;

		oldMean = right.m_sum / Max(1.0f, right.m_weight);
		newWeight = Max(1.0f, right.m_weight - weight);
		delta = (mean = (sum = right.m_sum - weighted) / newWeight) - oldMean;
		right.m_sum = sum;
		right.m_variance += delta.Square() * right.m_weight;
		right.m_weight = newWeight;
		right.m_variance -= (colour - mean).Square() * weight;

		double total = Total(left.m_variance, right.m_variance);
		if (best > total) {
			best = total;
			bestSplit = i;
		}
	}
	return bestSplit;
}

// Mean, number of pixels and main axis of the colours
static void
FindAxis(sUsedColour **colours, int32 first, int32 count, sQuantColour &axis, sColourBox &box)
{
	int32 i, j, n;
	double pixels;
	double weight = 0.0;
	box.m_mean.Set(0.0, 0.0, 0.0, 0.0);
	box.m_weight = 0.0;
	if (count <= 0)
		return;
	for (n = 0; n < count; n++) {
		sUsedColour *colour = colours[first + n];
		pixels = colour->m_count;
		weight += pixels;
		box.m_mean += colour->m_colour * pixels;
	}
	box.m_mean /= weight;
	box.m_weight = weight;

	//! GUESS: something was summed here that nobody reads, inferred from the compiler's tables; what it was is not
	//! known. SetBox works the variance out anew
	double variance = 0.0;
	double covariance[4][4], vectors[4][4];
	for (i = 0; i < 4; i++)
		for (j = 0; j < 4; j++)
			vectors[i][j] = covariance[i][j] = 0.0;
	for (n = 0; n < count; n++) {
		sUsedColour *colour = colours[first + n];
		pixels = colour->m_count;
		double delta[4];
		delta[0] = colour->m_colour.y - box.m_mean.y;
		delta[1] = colour->m_colour.z - box.m_mean.z;
		delta[2] = colour->m_colour.x - box.m_mean.x;
		delta[3] = colour->m_colour.a - box.m_mean.a;
		for (i = 0; i < 4; i++) {
			variance += delta[i] * delta[i];
			for (j = 0; j < 4; j++)
				covariance[i][j] += delta[i] * delta[j] * pixels;
		}
	}
	for (i = 0; i < 4; i++)
		for (j = 0; j < 4; j++)
			covariance[i][j] /= box.m_weight;
	for (i = 0; i < 4; i++)
		vectors[i][i] = 1.0;
	FindEigenvectors(4, covariance, vectors, powf(10.0f, -16.0f));
	int32 main = 2;
	double value = covariance[2][2];
	for (n = 0; n < 4; n++)
		if (value < covariance[n][n]) {
			value = covariance[n][n];
			main = n;
		}
	axis.Set(vectors[2][main], vectors[0][main], vectors[1][main], vectors[3][main]);
}

static void
SetBox(sColourBox *boxes, sUsedColour **colours, int32 index, int32 first, int32 count)
{
	double variance = 0.0;
	sColourBox &box = boxes[index];
	box.m_first = first;
	box.m_count = count;
	FindAxis(colours, first, count, box.m_axis, box);
	for (int32 i = first; i < first + count; i++)
		variance += colours[i]->m_colour.DistanceSquared(boxes[index].m_mean) * colours[i]->m_count;
	boxes[index].m_variance = variance;
}

static inline bool
Less(const sUsedColour *a, const sUsedColour *b)
{
	return a->m_key < b->m_key;
}

// The quicksort of the GNU C library as a template: parts of up to four elements are left to the insertion sort at the
// end
template<class T> void
Sort(T *base, int32 count)
{
	struct sPart {
		T *first, *last;
	};
	T *end = base + (count - 1);
	T *first, *last, *left, *right;
	if (count > 4) {
		sPart stack[32];
		first = base;
		last = end;
		sPart *top = stack + 1;
		while (stack < top) {
			T *middle = first + (last - first) / 2;
			if (Less(*middle, *first))
				_STL::swap(*middle, *first);
			if (Less(*last, *middle)) {
				_STL::swap(*middle, *last);
				if (Less(*middle, *first))
					_STL::swap(*middle, *first);
			}
			left = first + 1;
			right = last - 1;
			do {
				while (Less(*left, *middle))
					left++;
				while (Less(*middle, *right))
					right--;
				if (left < right) {
					_STL::swap(*left, *right);
					if (middle == left)
						middle = right;
					else if (middle == right)
						middle = left;
					left++;
					right--;
				} else if (left == right) {
					left++;
					right--;
					break;
				}
			} while (left <= right);
			if (right - first <= 4) {
				if (last - left <= 4) {
					top--;
					first = top->first;
					last = top->last;
				} else
					first = left;
			} else if (last - left <= 4)
				last = right;
			else if (right - first > last - left) {
				top->first = first;
				top->last = right;
				top++;
				first = left;
			} else {
				top->first = left;
				top->last = last;
				top++;
				last = right;
			}
		}
	}
	T *limit = base + 4 > end ? end : base + 4;
	//! MAYBE: the same two variables for both loops, needed for the match
	T *tmp = base, *run;
	for (run = tmp + 1; run <= limit; run++)
		if (Less(*run, *tmp))
			tmp = run;
	if (tmp != base)
		_STL::swap(*tmp, *base);
	for (run = base + 2; run <= end; run++) {
		tmp = run - 1;
		while (Less(*run, *tmp))
			tmp--;
		tmp++;
		if (tmp != run) {
			T value = *run;
			last = run;
			first = run;
			while (--first >= tmp) {
				*last = *first;
				last = first;
			}
			*last = value;
		}
	}
}

// Splits a box in two; false if all its colours stay together
static bool
SplitBox(sColourBox *boxes, sUsedColour **colours, int32 index, int32 newIndex)
{
	int32 i;
	int32 count = boxes[index].m_count;
	int32 first = boxes[index].m_first;
	if (count >= 2) {
		//! @bug the distance from the axis as if that were a point; the projection on the axis was probably meant
		int32 last = first + count;
		for (i = first; i < last; i++)
			colours[i]->m_key = colours[i]->m_colour.DistanceSquared(boxes[index].m_axis);
		Sort(&colours[first], count);
		i = FindSplit(colours, first, count);
		if ((i > 0 && count - i > 0) || (count == 2 && (i = 1))) {
			SetBox(boxes, colours, index, first, i);
			SetBox(boxes, colours, newIndex, first + i, count - i);
			return true;
		}
	}
	SetBox(boxes, colours, index, first, count);
	boxes[index].m_variance = 0.0;
	return false;
}

//! MAYBE: a helper of ours, whether the original had one is not known
static inline float
MaxComponent(int32 bits)
{
	return bits ? (1 << bits) - 1 : 0.0f;
}

// Finds the colours for the colours that were added
void
cColourQuantizer::Build(int32 numColours)
{
	ClearTable();
	int32 numUsed = m_numUsedColours;
	if (numUsed == 0)
		return;
	sUsedColour *used = new sUsedColour[numUsed];
	sUsedColour **colours = new sUsedColour *[m_numUsedColours];
	float maxAlpha = MaxComponent(m_alphaBits);
	float maxRed = MaxComponent(m_redBits);
	float maxGreen = MaxComponent(m_greenBits);
	float maxBlue = MaxComponent(m_blueBits);
	float alphaScale = maxAlpha > 0.0f ? 1.0f / maxAlpha : 0.0f;
	float redScale = maxRed > 0.0f ? 1.0f / maxRed : 0.0f;
	float greenScale = maxGreen > 0.0f ? 1.0f / maxGreen : 0.0f;
	float blueScale = maxBlue > 0.0f ? 1.0f / maxBlue : 0.0f;

	// all leaves of the tree; the way to a leaf gives the bits of its colour
	{
		int32 n = 0;
		struct {
			cTree16Node<cColourQuantizerTally> *node;
			int32 child;
		} stack[64], *top = stack;
		cTree16Node<cColourQuantizerTally> *node = &m_tree;
		int32 child = 0;
		int32 alpha = 0, red = 0, green = 0, blue = 0;
		sUsedColour **next = colours;
		for (;;) {
			while (child < 16) {
				if (node->GetChild(child)) {
					alpha = alpha << 1 | (child & 1);
					red = red << 1 | (child & 2) >> 1;
					green = green << 1 | (child & 4) >> 2;
					blue = blue << 1 | (child & 8) >> 3;
					top->node = node;
					top->child = child + 1;
					top++;
					node = node->GetChild(child);
					child = 0;
				} else
					child++;
			}
			if (top == stack)
				break;
			if (node->m_data.m_count) {
				float a = alpha * alphaScale;
				float r = red * redScale;
				float g = green * greenScale;
				float b = blue * blueScale;
				sUsedColour *colour = &used[n++];
				colour->m_colour.FromRGB(a, r, g, b, m_gammaIn);
				colour->m_count = node->m_data.m_count;
				*next++ = colour;
			}
			top--;
			alpha >>= 1;
			red >>= 1;
			green >>= 1;
			blue >>= 1;
			child = top->child;
			node = top->node;
		}
	}

	int32 numFound = 0;
	if (m_numUsedColours < numColours) {
		sQuantizerEntry *entry = m_colours;
		for (int32 i = 0; i < m_numUsedColours; i++) {
			float a, r, g, b;
			used[i].m_colour.ToRGB(m_gammaOut, a, r, g, b);
			int32 alpha = a * maxAlpha;
			int32 red = r * maxRed;
			int32 green = g * maxGreen;
			int32 blue = b * maxBlue;
			bool isNew = true;
			for (int32 j = 0; j < numFound; j++) {
				const sQuantizerEntry &other = m_colours[j];
				if (other.m_alpha == alpha && other.m_red == red && other.m_green == green && other.m_blue == blue)
					isNew = false;
			}
			if (isNew) {
				numFound++;
				entry->m_alpha = alpha;
				entry->m_red = red;
				entry->m_green = green;
				entry->m_blue = blue;
				entry->m_colour = used[i].m_colour;
				entry++;
			}
		}
	} else {
		sColourBox boxes[768 + 1];
		SetBox(boxes, colours, 0, 0, m_numUsedColours);
		int32 numBoxes = 1;
		while (numFound < numColours) {
			// split the box with the largest variance
			int32 largest = 0;
			double variance = boxes[0].m_variance;
			for (int32 i = 1; i < numBoxes; i++)
				if (variance < boxes[i].m_variance) {
					variance = boxes[i].m_variance;
					largest = i;
				}
			if (variance <= 0.0)
				break;
			if (SplitBox(boxes, colours, largest, numBoxes)) {
				numBoxes++;
				// boxes can give the same colour, so count the different ones again
				numFound = 0;
				sQuantizerEntry *entry = m_colours;
				for (int32 i = 0; i < numBoxes && numFound < numColours; i++) {
					float a, r, g, b;
					boxes[i].m_mean.ToRGB(m_gammaOut, a, r, g, b);
					int32 alpha = a * maxAlpha;
					int32 red = r * maxRed;
					int32 green = g * maxGreen;
					int32 blue = b * maxBlue;
					bool isNew = true;
					for (int32 j = 0; j < numFound; j++) {
						const sQuantizerEntry &other = m_colours[j];
						if (other.m_alpha == alpha && other.m_red == red && other.m_green == green &&
							other.m_blue == blue)
							isNew = false;
					}
					if (isNew) {
						numFound++;
						entry->m_alpha = alpha;
						entry->m_red = red;
						entry->m_green = green;
						entry->m_blue = blue;
						entry->m_colour = boxes[i].m_mean;
						entry++;
					}
				}
			}
			if (numBoxes >= 768)
				break;
		}
	}
	m_numColours = numFound;
	delete colours;
	delete used;
}

int32
cColourQuantizer::Find(int32 alpha, int32 red, int32 green, int32 blue)
{
	float alphaScale = m_alphaBits ? 1.0f / ((1 << m_alphaBits) - 1) : 0.0f;
	float redScale = m_redBits ? 1.0f / ((1 << m_redBits) - 1) : 0.0f;
	float greenScale = m_greenBits ? 1.0f / ((1 << m_greenBits) - 1) : 0.0f;
	float blueScale = m_blueBits ? 1.0f / ((1 << m_blueBits) - 1) : 0.0f;
	sQuantColour colour;
	colour.FromRGB(alpha * alphaScale, red * redScale, green * greenScale, blue * blueScale, m_gammaIn);
	return FindNearest(colour);
}

int32
cColourQuantizer::FindNearest(const sQuantColour &colour)
{
	double cy = colour.y, cz = colour.z, cx = colour.x;
	int32 y = (int32)floorf((cy + 0.5) * 32.0);
	int32 z = (int32)floorf((cz + 0.5) * 32.0);
	int32 x = (int32)floorf(cx * 32.0);
	int32 i = 0;
	if (y >= 0) {
		i = y;
		i = Min(31, i);
	}
	int32 j = 0;
	if (z >= 0) {
		j = z;
		j = Min(31, j);
	}
	int32 k = 0;
	if (x >= 0) {
		k = x;
		k = Min(31, k);
	}
	int16 *list = m_nearest[i][j][k];
	if (list == nil) {
		// all colours that are not further from the middle of the cell than the nearest one and the diagonal of the
		// cell
		double diagonal = SqrtAsm(3.0f / 1024.0f);
		double step = 1.0 / 32.0;
		sQuantColour middle;
		int16 found[264];
		double distances[256];
		// from here on cy, cz, cx are the middle of the cell (the original keeps them in the same registers)
		cy = i * step - 0.5;
		cz = j * step - 0.5;
		cx = k * step;
		cy += step * 0.5;
		cz += step * 0.5;
		cx += step * 0.5;
		middle.Set(cx, cy, cz, 0.0);
		double nearest = 1.0;
		for (int32 n = 0; n < m_numColours; n++) {
			const sQuantColour &c = m_colours[n].m_colour;
			//! GUESS: an empty macro, such as an assert of the debug version
			do {
			} while (0);
			middle.a = c.a;
			double distance = SqrtAsm(middle.DistanceSquared(m_colours[n].m_colour));
			distances[n] = distance;
			if (distance < nearest)
				nearest = distance;
		}
		nearest += diagonal;
		int32 numFound = 0;
		for (int32 n = 0; n < m_numColours; n++)
			if (distances[n] < nearest)
				found[numFound++] = n;
		found[numFound++] = -1;
		list = new int16[numFound];
		memcpy(list, found, numFound * sizeof(int16));
		m_nearest[i][j][k] = list;
	}
	int32 best = *list++;
	int32 n = *list++;
	if (n > 0) {
		double bestDistance = colour.DistanceSquared(m_colours[best].m_colour);
		do {
			double distance = colour.DistanceSquared(m_colours[n].m_colour);
			if (distance < bestDistance) {
				best = n;
				bestDistance = distance;
			}
			n = *list++;
		} while (n >= 0);
	}
	return best;
}

template<class T> cTree16Node<T> *
cTree16Node<T>::FindOrAdd(int32 a, int32 b, int32 c, int32 d, int32 depth)
{
	cTree16Node *node = this;
	while (depth) {
		depth--;
		int32 i = (a >> depth & 1) | ((b >> depth) << 1 & 2) | ((c >> depth) << 2 & 4) | ((d >> depth) << 3 & 8);
		if (node->m_children[i] == nil)
			node->SetChild(i, new cTree16Node);
		node = node->GetChild(i);
	}
	return node;
}

}
