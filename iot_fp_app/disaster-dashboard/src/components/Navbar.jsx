import React from "react";

/*
  nav bar:
  simple top navigation bar with a title on the left and user info on the right
  styled with a dark background and subtle shadow
*/

const Navbar = ({ title }) => {
  return (
    <div className="w-full bg-gray-900 text-white flex items-center justify-between px-6 h-16 shadow">
      <h2 className="text-xl font-semibold">{title}</h2>
      <div>Logged in as Admin</div>
    </div>
  );
};

export default Navbar;
