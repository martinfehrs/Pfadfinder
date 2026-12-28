module pfadfinder;

namespace pfadfinder
{
    void default_system_environment::delete_path(default_system_environment::char_type* p) noexcept
    {
        delete[] p;
    }
}
