program p
  real :: a(10), r
  integer :: i
  if (a(1) > 0) then
    r = 1.0
  else if (a(2) > 0) then
    r = 2.0
  end if
  if (a(3) > 0) r = 4.0
  do i = 1, 10
    if (a(i) < 0.0) a(i) = 0.0
  end do
end program
