// Distributed under the BSD License
// (See accompanying file LICENSE.txt or copy at
// http://www.opensource.org/licenses/bsd-license.php)
//
#include <liblas/liblas.hpp>
#include <liblas/filter.hpp>
#include <tut/tut.hpp>
#include <sstream>
#include <string>
#include <vector>

namespace tut
{
    struct lasfilter_data
    {
        liblas::Header header_;
        std::vector<liblas::Point> points_;

        lasfilter_data()
        {
            // X is the number of the point, used by kept()
            //  classification, return number, number of returns, scan angle
            add(1, 1, 1, 0);
            add(2, 1, 2, 0);
            add(2, 2, 2, 0);
            add(3, 3, 3, 0);
            add(4, 1, 1, 100); // not valid, the scan angle is larger than 90
        }

        void add(unsigned int classification, unsigned short number, unsigned short count, int angle)
        {
            liblas::Point point(&header_);
            point.SetRawX(static_cast<int>(points_.size()) + 1);
            point.SetClassification(liblas::Classification(classification));
            point.SetReturnNumber(number);
            point.SetNumberOfReturns(count);
            point.SetScanAngleRank(static_cast<signed char>(angle));
            points_.push_back(point);
        }

        // The numbers of the points that pass the filter
        std::string kept(liblas::FilterI& filter, liblas::FilterI::FilterType type)
        {
            filter.SetType(type);
            std::ostringstream numbers;
            for (std::vector<liblas::Point>::const_iterator it = points_.begin(); it != points_.end(); ++it)
            {
                if (filter.filter(*it)) numbers << it->GetRawX();
            }
            return numbers.str();
        }

        std::string included(liblas::FilterI& filter) { return kept(filter, liblas::FilterI::eInclusion); }
        std::string excluded(liblas::FilterI& filter) { return kept(filter, liblas::FilterI::eExclusion); }
    };

    typedef test_group<lasfilter_data> tg;
    typedef tg::object to;
    tg test_group_lasfilter("liblas::FilterI");

    // Test ClassificationFilter
    template<>
    template<>
    void to::test<1>()
    {
        std::vector<liblas::Classification> classes;
        liblas::ClassificationFilter empty(classes);
        ensure_equals("empty list, keep", included(empty), "12345");
        ensure_equals("empty list, drop", excluded(empty), "12345");

        classes.push_back(liblas::Classification(2));
        liblas::ClassificationFilter one(classes);
        ensure_equals("one class, keep", included(one), "23");
        ensure_equals("one class, drop", excluded(one), "145");

        classes.push_back(liblas::Classification(4));
        liblas::ClassificationFilter two(classes);
        ensure_equals("two classes, keep", included(two), "235");
        ensure_equals("two classes, drop", excluded(two), "14");
    }

    // Test ReturnFilter with a list of returns
    template<>
    template<>
    void to::test<2>()
    {
        std::vector<boost::uint16_t> returns;
        liblas::ReturnFilter empty(returns, false);
        ensure_equals("empty list, keep", included(empty), "12345");
        ensure_equals("empty list, drop", excluded(empty), "12345");

        returns.push_back(1);
        liblas::ReturnFilter one(returns, false);
        ensure_equals("one return, keep", included(one), "125");
        ensure_equals("one return, drop", excluded(one), "34");

        returns.push_back(3);
        liblas::ReturnFilter two(returns, false);
        ensure_equals("two returns, keep", included(two), "1245");
        ensure_equals("two returns, drop", excluded(two), "3");
    }

    // Test ReturnFilter for last returns
    template<>
    template<>
    void to::test<3>()
    {
        liblas::ReturnFilter last(std::vector<boost::uint16_t>(), true);
        ensure_equals("keep", included(last), "1345");
        ensure_equals("drop", excluded(last), "2");
    }

    // Test BoundsFilter
    template<>
    template<>
    void to::test<4>()
    {
        double const x2 = points_[1].GetX();
        double const x4 = points_[3].GetX();
        liblas::BoundsFilter bounds(x2, -1, x4, 1);
        ensure_equals("keep", included(bounds), "234");
        ensure_equals("drop", excluded(bounds), "15");
    }

    // Test ValidationFilter
    template<>
    template<>
    void to::test<5>()
    {
        liblas::ValidationFilter valid;
        ensure_equals("keep", included(valid), "1234");
        ensure_equals("drop", excluded(valid), "5");
    }
}
